// v3.3 P1-1：语音流式上屏纯逻辑（不依赖 Win32 / sherpa，可在 Linux 单测）
// 思路：说话过程中只把「跨两次识别结果都不变」的稳定前缀上屏；收尾时把最终文本
// （热词替换 / 口语整理 / 标点）与已上屏前缀对齐：前缀一致只补尾巴，不一致则退格修正。
#pragma once
#include <string>

namespace xuyuan {

inline bool StartsWithW(const std::wstring& s, const std::wstring& prefix) {
    return s.size() >= prefix.size() && s.compare(0, prefix.size(), prefix) == 0;
}

inline size_t LongestCommonPrefix(const std::wstring& a, const std::wstring& b) {
    size_t n = a.size() < b.size() ? a.size() : b.size();
    size_t i = 0;
    while (i < n && a[i] == b[i]) ++i;
    return i;
}

inline bool IsAsciiWordChar(wchar_t c) {
    return (c >= L'0' && c <= L'9') || (c >= L'a' && c <= L'z') || (c >= L'A' && c <= L'Z') || c == L'\'';
}

// 中途可安全上屏的稳定前缀：
// 1) 必须是 committed 的延续（committed 为空则从 0 开始）；
// 2) 只取 prevPartial 与 curPartial 的共同前缀（两次结果都一致才算稳定）；
// 3) 保留最后一个字先不上屏（它最可能被下一帧改写）；
// 4) 不在英文/数字单词中间切断。
inline std::wstring StableCommitTarget(const std::wstring& prevPartial,
                                       const std::wstring& curPartial,
                                       const std::wstring& committed) {
    if (curPartial.size() <= committed.size()) return L"";
    if (!StartsWithW(curPartial, committed)) return L"";   // 已上屏前缀被识别结果改写，等收尾统一对账
    size_t common = LongestCommonPrefix(prevPartial, curPartial);
    if (common < committed.size()) common = committed.size();
    size_t avail = common;
    if (avail >= curPartial.size()) avail = curPartial.size() > 0 ? curPartial.size() - 1 : 0;
    // 不切断英文/数字单词
    while (avail > committed.size() && avail > 0 && IsAsciiWordChar(curPartial[avail - 1])) --avail;
    // 不切断 UTF-16 代理对
    if (avail > committed.size() && avail > 0) {
        wchar_t c = curPartial[avail - 1];
        if (c >= 0xD800 && c <= 0xDBFF) --avail;
    }
    if (avail <= committed.size()) return L"";
    return curPartial.substr(0, avail);
}

// 退格次数：按用户感知字符算（代理对算 1 个，普通 BMP 字符 1 个）
inline int CountBackspaces(const std::wstring& s) {
    int n = 0;
    for (size_t i = 0; i < s.size(); ++i) {
        wchar_t c = s[i];
        if (c >= 0xD800 && c <= 0xDBFF && i + 1 < s.size() && s[i + 1] >= 0xDC00 && s[i + 1] <= 0xDFFF) ++i;
        ++n;
    }
    return n;
}

struct FinalReconcile {
    size_t keep = 0;          // 已上屏文本中与最终文本一致的公共前缀长度
    int backspaces = 0;       // 需要向宿主机发送的退格次数
    std::wstring suffix;      // 对齐后需要补发的最终文本后缀
};

// 收尾对账：committed 是说话中途已发出的原文，finalText 是最终要上屏的文本
inline FinalReconcile PlanFinalReconcile(const std::wstring& committed, const std::wstring& finalText) {
    FinalReconcile r;
    r.keep = LongestCommonPrefix(committed, finalText);
    // 公共前缀不能切在 UTF-16 代理对中间：退一位保留完整字符，避免向宿主发送孤立代理码元
    if (r.keep > 0 && r.keep < committed.size()) {
        wchar_t prev = committed[r.keep - 1];
        wchar_t next = committed[r.keep];
        if (prev >= 0xD800 && prev <= 0xDBFF && next >= 0xDC00 && next <= 0xDFFF) --r.keep;
    }
    if (r.keep < committed.size()) r.backspaces = CountBackspaces(committed.substr(r.keep));
    if (r.keep < finalText.size()) r.suffix = finalText.substr(r.keep);
    return r;
}

} // namespace xuyuan
