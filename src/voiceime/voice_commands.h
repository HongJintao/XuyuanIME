// v3.4 P2-1：语音指令解析（纯逻辑，可 Linux 单测）
// 只在整段终稿时执行，避免「换行 / 发送」这类短词在识别中途误触发。
#pragma once
#include <string>

namespace xuyuan {

enum class VoiceCommand {
    None = 0,
    NewLine,        // 换行 / 回车 / 另起一行
    NewParagraph,   // 新段落 / 另起一段
    DeleteLast,     // 删除上句 / 删掉上句
    Send,           // 发送 / 发出
};

inline std::wstring VcTrim(const std::wstring& s) {
    size_t a = 0, b = s.size();
    auto isSpace = [](wchar_t c) {
        return c == L' ' || c == L'\t' || c == L'\r' || c == L'\n' || c == 0x3000;
    };
    while (a < b && isSpace(s[a])) ++a;
    while (b > a && isSpace(s[b - 1])) --b;
    return s.substr(a, b - a);
}

inline bool VcIsPunct(wchar_t c) {
    return c == L'。' || c == L'，' || c == L'、' || c == L'！' || c == L'？' ||
           c == L'.' || c == L',' || c == L'!' || c == L'?' || c == L'；' || c == L';' ||
           c == L'：' || c == L':' || c == L'…';
}

// 只接受「整句就是一条指令」（忽略首尾空白与末尾标点）：
// 这样「今天天气不错，换行」不会被误当指令；需要混合指令时用户分两句说。
inline VoiceCommand ParseVoiceCommand(const std::wstring& raw) {
    std::wstring s = VcTrim(raw);
    while (!s.empty() && VcIsPunct(s.back())) {
        s.pop_back();
        s = VcTrim(s);
    }
    if (s.empty()) return VoiceCommand::None;
    if (s == L"换行" || s == L"回车" || s == L"另起一行" || s == L"下一行") return VoiceCommand::NewLine;
    if (s == L"新段落" || s == L"另起一段" || s == L"新的一段" || s == L"新起一段") return VoiceCommand::NewParagraph;
    if (s == L"删除上句" || s == L"删掉上句" || s == L"删除上一句" || s == L"删掉上一句") return VoiceCommand::DeleteLast;
    if (s == L"发送" || s == L"发出" || s == L"发送出去") return VoiceCommand::Send;
    return VoiceCommand::None;
}

inline const wchar_t* VoiceCommandName(VoiceCommand c) {
    switch (c) {
        case VoiceCommand::NewLine: return L"newline";
        case VoiceCommand::NewParagraph: return L"newparagraph";
        case VoiceCommand::DeleteLast: return L"deletelast";
        case VoiceCommand::Send: return L"send";
        default: return L"none";
    }
}

} // namespace xuyuan
