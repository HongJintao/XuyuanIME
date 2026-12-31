// v3.3 P1-2：口语整理纯规则引擎（保守、本地、零成本、可单测、默认关闭）
// 规则：去掉句首/分句开头的口头语；合并 3 次以上卡壳重复；识别「不对，改成…」保留改口后的内容。
#pragma once
#include <string>
#include <vector>

namespace xuyuan {

inline bool IsCleanPunct(wchar_t c) {
    return c == L'，' || c == L',' || c == L'。' || c == L'.' || c == L'！' || c == L'!' ||
           c == L'？' || c == L'?' || c == L'；' || c == L';' || c == L'：' || c == L':' ||
           c == L'、' || c == L' ' || c == L'\t' || c == L'\n' || c == L'\r';
}

inline bool IsClauseBoundary(wchar_t c) {
    return c == L'，' || c == L',' || c == L'。' || c == L'.' || c == L'！' || c == L'!' ||
           c == L'？' || c == L'?' || c == L'；' || c == L';' || c == L'：' || c == L':' ||
           c == L'、' || c == L'\n' || c == L' ';
}

inline void TrimCleanWs(std::wstring& s) {
    size_t a = 0, b = s.size();
    while (a < b && (s[a] == L' ' || s[a] == L'\t' || s[a] == L'\r' || s[a] == L'\n')) ++a;
    while (b > a && (s[b - 1] == L' ' || s[b - 1] == L'\t' || s[b - 1] == L'\r' || s[b - 1] == L'\n')) --b;
    s = s.substr(a, b - a);
}

inline std::wstring TrimCleanWsCopy(const std::wstring& s) {
    std::wstring t = s;
    TrimCleanWs(t);
    return t;
}

inline bool CleanEndsWith(const std::wstring& s, const std::wstring& suf) {
    return s.size() >= suf.size() && s.compare(s.size() - suf.size(), suf.size(), suf) == 0;
}

// 1) 改口：取最后一次「不对/不是/错了 + 改成/应该是/我是说/纠正一下」之后的内容
inline std::wstring ApplyCorrectionCut(const std::wstring& in) {
    static const wchar_t* kMarkers[] = {
        L"不对，改成", L"不对改成", L"不对,改成", L"不对, 改成",
        L"不对，应该是", L"不对应该是", L"不对，我是说", L"不对我是说",
        L"不是，我是说", L"不是我是说", L"不是，改成", L"不是改成",
        L"错了，改成", L"错了改成", L"错了，应该是",
        L"纠正一下，", L"更正一下，", L"重说一下，",
    };
    size_t bestPos = std::wstring::npos, bestLen = 0;
    for (const wchar_t* m : kMarkers) {
        std::wstring marker(m);
        size_t pos = in.rfind(marker);
        if (pos != std::wstring::npos && (bestPos == std::wstring::npos || pos > bestPos)) {
            bestPos = pos;
            bestLen = marker.size();
        }
    }
    if (bestPos == std::wstring::npos) return in;
    std::wstring tail = in.substr(bestPos + bestLen);
    size_t k = 0;
    while (k < tail.size() && (tail[k] == L' ' || tail[k] == L'，' || tail[k] == L',' || tail[k] == L'：' || tail[k] == L':')) ++k;
    if (k >= tail.size()) return in;   // 只有改口标记、没有内容：不处理
    return tail.substr(k);
}

// 2) 合并 3 次及以上的卡壳重复（"我我我"→"我"，"这个这个这个"→"这个"）；2 字重叠词不动（看看/说说）
inline std::wstring CollapseStutter(const std::wstring& in) {
    std::wstring out;
    size_t i = 0, n = in.size();
    while (i < n) {
        bool collapsed = false;
        for (size_t unit = 1; unit <= 4 && i + unit * 3 <= n; ++unit) {
            bool same = true;
            for (size_t k = 0; k < unit && same; ++k)
                if (in[i + k] != in[i + unit + k] || in[i + k] != in[i + 2 * unit + k]) same = false;
            if (!same) continue;
            // 语气/拟声叠词不合并（哈哈哈/呵呵呵/嘿嘿嘿）
            wchar_t c = in[i];
            if (unit == 1 && (c == L'哈' || c == L'呵' || c == L'嘿' || c == L'嘻' || c == L'呜' ||
                              c == L'啊' || c == L'呀' || c == L'哇' || c == L'嗯')) continue;
            out.append(in, i, unit);
            size_t j = i + unit * 3;
            while (j + unit <= n && in.compare(j, unit, in, i, unit) == 0) j += unit;
            i = j;
            collapsed = true;
            break;
        }
        if (!collapsed) out.push_back(in[i++]);
    }
    return out;
}

// 3) 去掉分句开头的口头语：嗯/呃/额/唔；「那个」「就是」只在后面紧跟标点或连续重复时按口头语去掉
inline std::wstring StripLeadingFillers(const std::wstring& in) {
    std::wstring out;
    size_t i = 0, n = in.size();
    bool atClauseStart = true;
    while (i < n) {
        size_t skip = 0;
        if (atClauseStart) {
            wchar_t c = in[i];
            if (c == L'嗯' || c == L'呃' || c == L'额' || c == L'唔') {
                skip = 1;
            } else if (in.compare(i, 2, L"那个") == 0) {
                size_t j = i;
                while (in.compare(j, 2, L"那个") == 0) j += 2;
                if (j >= n || IsClauseBoundary(in[j])) skip = j - i;
            } else if (in.compare(i, 2, L"就是") == 0) {
                size_t j = i;
                while (in.compare(j, 2, L"就是") == 0) j += 2;
                if (j >= n || IsClauseBoundary(in[j])) skip = j - i;
            }
        }
        if (skip > 0) {
            i += skip;
            // 口头语后面跟的逗号一并吃掉（分句开头的顿号/逗号）
            while (i < n && (in[i] == L'，' || in[i] == L',' || in[i] == L'、' || in[i] == L' ')) ++i;
            atClauseStart = true;
            continue;
        }
        wchar_t ch = in[i++];
        out.push_back(ch);
        atClauseStart = IsClauseBoundary(ch);
    }
    return out;
}

// 清理重复/悬空标点与中文间多余空格
inline std::wstring TidyPunct(const std::wstring& in) {
    std::wstring out;
    for (size_t i = 0; i < in.size(); ++i) {
        wchar_t c = in[i];
        if (c == L' ' && !out.empty()) {
            bool prevCn = out.back() >= 0x4E00 && out.back() <= 0x9FFF;
            bool nextCn = i + 1 < in.size() && in[i + 1] >= 0x4E00 && in[i + 1] <= 0x9FFF;
            if (prevCn || nextCn) continue;   // 去掉中文之间的空格
        }
        if (!out.empty()) {
            wchar_t p = out.back();
            bool pComma = (p == L'，' || p == L',' || p == L'、');
            if (pComma && (c == L'，' || c == L',' || c == L'、' || c == L'。' || c == L'.')) {
                if (c == L'。' || c == L'.') out.back() = c;   // 「，。」→「。」
                continue;
            }
        }
        out.push_back(c);
    }
    // 去掉开头悬空逗号/空格
    size_t a = 0;
    while (a < out.size() && (out[a] == L'，' || out[a] == L',' || out[a] == L'、' || out[a] == L' ')) ++a;
    if (a > 0) out = out.substr(a);
    return out;
}

inline std::wstring CleanupSpokenText(const std::wstring& raw, bool* changed = nullptr) {
    std::wstring s = TrimCleanWsCopy(raw);
    if (s.empty()) {
        if (changed) *changed = false;
        return s;
    }
    s = ApplyCorrectionCut(s);
    s = CollapseStutter(s);
    s = StripLeadingFillers(s);
    s = TidyPunct(s);
    TrimCleanWs(s);
    if (changed) *changed = (s != raw);
    return s;
}

} // namespace xuyuan
