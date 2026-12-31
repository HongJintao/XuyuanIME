// v3.4 P2-2：WASAPI 采集后端（共享 / 独占，16k 单声道 16bit；失败时由调用方回退 waveIn）
// 说明：共享模式使用 AUTOCONVERTPCM 让音频引擎重采样到 16k；独占模式尽量直采 16k。
#pragma once
#ifdef _WIN32
#ifndef INITGUID
#define INITGUID
#endif
#include <windows.h>
#include <mmdeviceapi.h>
#include <audioclient.h>
#include <mmreg.h>
#include <objbase.h>
#include <vector>
#include <string>

#ifndef AUDCLNT_STREAMFLAGS_AUTOCONVERTPCM
#define AUDCLNT_STREAMFLAGS_AUTOCONVERTPCM 0x80000000
#endif
#ifndef AUDCLNT_STREAMFLAGS_SRC_DEFAULT_QUALITY
#define AUDCLNT_STREAMFLAGS_SRC_DEFAULT_QUALITY 0x08000000
#endif

class WasapiCapture {
public:
    WasapiCapture() = default;
    ~WasapiCapture() { Stop(); }
    WasapiCapture(const WasapiCapture&) = delete;
    WasapiCapture& operator=(const WasapiCapture&) = delete;

    // deviceIndex: -1 = 系统默认采集设备；>=0 = eCapture 设备枚举序号
    bool Start(int deviceIndex, bool wantExclusive, std::wstring* errOut = nullptr) {
        Stop();
        event_ = CreateEventW(nullptr, FALSE, FALSE, nullptr);
        if (!event_) { SetErr(errOut, L"CreateEvent 失败"); return false; }

        HRESULT hr = CoCreateInstance(CLSID_MMDeviceEnumerator, nullptr, CLSCTX_ALL,
                                      IID_IMMDeviceEnumerator, (void**)&enumerator_);
        if (FAILED(hr) || !enumerator_) { SetErr(errOut, L"WASAPI 枚举器创建失败"); Stop(); return false; }

        if (deviceIndex < 0) {
            hr = enumerator_->GetDefaultAudioEndpoint(eCapture, eConsole, &device_);
        } else {
            IMMDeviceCollection* col = nullptr;
            hr = enumerator_->EnumAudioEndpoints(eCapture, DEVICE_STATE_ACTIVE, &col);
            if (SUCCEEDED(hr) && col) {
                UINT count = 0;
                col->GetCount(&count);
                if ((UINT)deviceIndex < count) hr = col->Item((UINT)deviceIndex, &device_);
                else { hr = E_FAIL; SetErr(errOut, L"录音设备序号超出范围"); }
                col->Release();
            }
        }
        if (FAILED(hr) || !device_) { SetErr(errOut, L"找不到录音设备"); Stop(); return false; }

        hr = device_->Activate(IID_IAudioClient, CLSCTX_ALL, nullptr, (void**)&client_);
        if (FAILED(hr) || !client_) { SetErr(errOut, L"音频客户端激活失败"); Stop(); return false; }

        WAVEFORMATEX wfx{};
        wfx.wFormatTag = WAVE_FORMAT_PCM;
        wfx.nChannels = 1;
        wfx.nSamplesPerSec = 16000;
        wfx.wBitsPerSample = 16;
        wfx.nBlockAlign = 2;
        wfx.nAvgBytesPerSec = 32000;
        wfx.cbSize = 0;

        bool started = false;
        if (wantExclusive) {
            WAVEFORMATEX* closest = nullptr;
            hr = client_->IsFormatSupported(AUDCLNT_SHAREMODE_EXCLUSIVE, &wfx, &closest);
            if (closest) CoTaskMemFree(closest);
            if (hr == S_OK) {
                hr = client_->Initialize(AUDCLNT_SHAREMODE_EXCLUSIVE,
                                         AUDCLNT_STREAMFLAGS_EVENTCALLBACK,
                                         2000000, 2000000, &wfx, nullptr);
                if (SUCCEEDED(hr)) started = true;
                else LogFallback(errOut, L"独占模式打开失败，回退共享模式");
            } else {
                LogFallback(errOut, L"设备不支持独占 16k，回退共享模式");
            }
        }
        if (!started) {
            DWORD flags = AUDCLNT_STREAMFLAGS_EVENTCALLBACK | AUDCLNT_STREAMFLAGS_AUTOCONVERTPCM |
                          AUDCLNT_STREAMFLAGS_SRC_DEFAULT_QUALITY;
            hr = client_->Initialize(AUDCLNT_SHAREMODE_SHARED, flags, 1000000, 0, &wfx, nullptr);
            if (FAILED(hr)) {
                // 某些旧驱动不认 AUTOCONVERT 标志：去掉它再试一次
                hr = client_->Initialize(AUDCLNT_SHAREMODE_SHARED, AUDCLNT_STREAMFLAGS_EVENTCALLBACK,
                                         1000000, 0, &wfx, nullptr);
            }
            if (FAILED(hr)) { SetErr(errOut, L"WASAPI 初始化失败"); Stop(); return false; }
        }

        hr = client_->GetService(IID_IAudioCaptureClient, (void**)&capture_);
        if (FAILED(hr) || !capture_) { SetErr(errOut, L"WASAPI 采集服务获取失败"); Stop(); return false; }
        hr = client_->SetEventHandle(event_);
        if (FAILED(hr)) { SetErr(errOut, L"WASAPI 事件绑定失败"); Stop(); return false; }
        hr = client_->Start();
        if (FAILED(hr)) { SetErr(errOut, L"WASAPI 启动失败"); Stop(); return false; }
        started_ = true;
        return true;
    }

    // 阻塞等待一包（最多 timeoutMs），把可用数据全部读出并转成 [-1,1] 浮点
    bool Read(std::vector<float>& out, DWORD timeoutMs) {
        if (!started_ || !capture_) return false;
        DWORD w = WaitForSingleObject(event_, timeoutMs);
        if (w != WAIT_OBJECT_0) return false;
        bool got = false;
        for (;;) {
            UINT32 packet = 0;
            if (FAILED(capture_->GetNextPacketSize(&packet)) || packet == 0) break;
            BYTE* data = nullptr;
            UINT32 frames = 0;
            DWORD flags = 0;
            HRESULT hr = capture_->GetBuffer(&data, &frames, &flags, nullptr, nullptr);
            if (FAILED(hr)) break;
            if (frames > 0 && data) {
                bool silent = (flags & AUDCLNT_BUFFERFLAGS_SILENT) != 0;
                size_t old = out.size();
                out.resize(old + frames);
                if (silent) {
                    for (size_t i = 0; i < frames; ++i) out[old + i] = 0.0f;
                } else {
                    const short* p = (const short*)data;
                    for (size_t i = 0; i < frames; ++i) out[old + i] = (float)p[i] / 32768.0f;
                }
                got = true;
            }
            capture_->ReleaseBuffer(frames);
        }
        return got;
    }

    void Stop() {
        if (client_ && started_) client_->Stop();
        started_ = false;
        if (capture_) { capture_->Release(); capture_ = nullptr; }
        if (client_) { client_->Release(); client_ = nullptr; }
        if (device_) { device_->Release(); device_ = nullptr; }
        if (enumerator_) { enumerator_->Release(); enumerator_ = nullptr; }
        if (event_) { CloseHandle(event_); event_ = nullptr; }
    }

private:
    static void SetErr(std::wstring* out, const wchar_t* msg) { if (out) *out = msg; }
    static void LogFallback(std::wstring* errOut, const wchar_t* msg) { if (errOut) *errOut = msg; }

    IMMDeviceEnumerator* enumerator_ = nullptr;
    IMMDevice* device_ = nullptr;
    IAudioClient* client_ = nullptr;
    IAudioCaptureClient* capture_ = nullptr;
    HANDLE event_ = nullptr;
    bool started_ = false;
};
#endif
