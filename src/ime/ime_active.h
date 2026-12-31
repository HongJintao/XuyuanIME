// XuyuanIME v3.1：输入法激活状态共享内存（DLL 写、状态栏读）
// DLL 在 TextService::Activate/Deactivate 时登记 (pid, tid)；
// 状态栏每 400ms 取前台窗口的 (pid, tid) 查表，判断「许愿输入法是否正被选中」，据此自动显示/隐藏。
#pragma once
#include <windows.h>

namespace xuyuan {

#pragma pack(push, 1)
struct ImeActiveEntry {
    DWORD pid;
    DWORD tid;
};
struct ImeActiveShm {
    DWORD magic;          // 'XIME'
    LONG  lock;           // 自旋锁
    DWORD count;          // 有效条目数
    ImeActiveEntry entries[128];
};
#pragma pack(pop)

static const wchar_t* const kImeActiveShmName = L"Local\\XuyuanIME_ImeActive_v1";
static const DWORD kImeActiveMagic = 0x58494D45u;   // 'XIME'

inline ImeActiveShm* ImeActiveOpen() {
    HANDLE h = OpenFileMappingW(FILE_MAP_ALL_ACCESS, FALSE, kImeActiveShmName);
    bool created = false;
    if (!h) {
        h = CreateFileMappingW(INVALID_HANDLE_VALUE, nullptr, PAGE_READWRITE, 0, sizeof(ImeActiveShm), kImeActiveShmName);
        created = true;
    }
    if (!h) return nullptr;
    void* p = MapViewOfFile(h, FILE_MAP_ALL_ACCESS, 0, 0, sizeof(ImeActiveShm));
    CloseHandle(h);
    if (!p) return nullptr;
    auto* shm = (ImeActiveShm*)p;
    if (created || shm->magic != kImeActiveMagic) {
        ZeroMemory(shm, sizeof(ImeActiveShm));
        shm->magic = kImeActiveMagic;
        shm->lock = 0;
        shm->count = 0;
    }
    return shm;
}

inline void ImeActiveAdd(ImeActiveShm* shm, DWORD pid, DWORD tid) {
    if (!shm) return;
    while (InterlockedCompareExchange(&shm->lock, 1, 0) != 0) Sleep(0);
    for (DWORD i = 0; i < shm->count && i < 128; ++i) {
        if (shm->entries[i].pid == pid && shm->entries[i].tid == tid) { InterlockedExchange(&shm->lock, 0); return; }
    }
    // 表满时先清理已退出进程的陈旧条目（宿主进程崩溃/强杀来不及 Deactivate 的情况）
    if (shm->count >= 128) {
        DWORD w = 0;
        for (DWORD i = 0; i < 128; ++i) {
            HANDLE hp = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, shm->entries[i].pid);
            DWORD code = 0;
            bool alive = hp && GetExitCodeProcess(hp, &code) && code == STILL_ACTIVE;
            if (hp) CloseHandle(hp);
            if (alive) { if (w != i) shm->entries[w] = shm->entries[i]; ++w; }
        }
        shm->count = w;
    }
    if (shm->count < 128) { shm->entries[shm->count].pid = pid; shm->entries[shm->count].tid = tid; ++shm->count; }
    InterlockedExchange(&shm->lock, 0);
}

inline void ImeActiveRemove(ImeActiveShm* shm, DWORD pid, DWORD tid) {
    if (!shm) return;
    while (InterlockedCompareExchange(&shm->lock, 1, 0) != 0) Sleep(0);
    for (DWORD i = 0; i < shm->count && i < 128; ++i) {
        if (shm->entries[i].pid == pid && shm->entries[i].tid == tid) {
            shm->entries[i] = shm->entries[shm->count - 1];
            --shm->count;
            break;
        }
    }
    InterlockedExchange(&shm->lock, 0);
}

inline bool ImeActiveHas(const ImeActiveShm* shm, DWORD pid, DWORD tid) {
    if (!shm || shm->magic != kImeActiveMagic) return false;
    bool found = false;
    while (InterlockedCompareExchange((LONG*)&shm->lock, 1, 0) != 0) Sleep(0);
    for (DWORD i = 0; i < shm->count && i < 128; ++i) {
        if (shm->entries[i].pid == pid && shm->entries[i].tid == tid) { found = true; break; }
    }
    InterlockedExchange((LONG*)&shm->lock, 0);
    return found;
}

inline void ImeActiveClose(ImeActiveShm* shm) {
    if (shm) UnmapViewOfFile(shm);
}

}  // namespace xuyuan