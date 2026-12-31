// XuyuanIME v3.2 人机共驾核心逻辑（纯标准 C++，不依赖 Win32，可在 Linux 单测）
//
// 1) ExtractLearnedTerm：用户改词后（选中改好的词/句，或整句重新选中）对比「上一次语音上屏文本」，
//    提取值得记住的新词（2~24 字、非停用词）。
// 2) CollectHotwordTargets：把 hotwords.txt 的替换目标 + learned_hotwords.txt 合并成偏置词列表。
// 3) BuildHotwordsWide：把词切成模型 tokens（每字一个 token，用空格分隔，一行一个短语），
//    仅保留 token 表里全部命中（含忽略符号）的词；缺字则跳过并计数，交给上层写日志。
#ifndef XUYUAN_LEARN_CORE_H
#define XUYUAN_LEARN_CORE_H

#include <string>
#include <vector>
#include <unordered_set>
#include <algorithm>
#include <cwctype>
#include <cwchar>

namespace xuyuan {

inline std::wstring TrimLearnWs(const std::wstring& in) {
    size_t a = 0, b = in.size();
    while (a < b && (in[a] == L' ' || in[a] == L'\t' || in[a] == L'\r' || in[a] == L'\n')) ++a;
    while (b > a && (in[b - 1] == L' ' || in[b - 1] == L'\t' || in[b - 1] == L'\r' || in[b - 1] == L'\n')) --b;
    return in.substr(a, b - a);
}

inline bool IsLearnPunct(wchar_t c) {
    switch (c) {
        case L'，': case L'。': case L'！': case L'？': case L'、': case L'；': case L'：':
        case L',': case L'.': case L'!': case L'?': case L';': case L':':
        case L'（': case L'）': case L'(': case L')': case L'“': case L'”': case L'"':
        case L'‘': case L'’': case L'《': case L'》': case L'【': case L'】': case L'…':
            return true;
        default:
            return false;
    }
}

inline std::wstring StripLearnPunct(const std::wstring& in) {
    std::wstring s = TrimLearnWs(in);
    while (!s.empty() && IsLearnPunct(s.front())) s.erase(s.begin());
    while (!s.empty() && IsLearnPunct(s.back())) s.pop_back();
    return TrimLearnWs(s);
}

// 是否值得记入个人词库：2~24 字；不含空白/句读；非纯数字；非高频停用词
inline bool IsLearnableTerm(const std::wstring& raw) {
    std::wstring s = StripLearnPunct(raw);
    if (s.size() < 2 || s.size() > 24) return false;
    bool allDigit = true;
    for (wchar_t c : s) {
        if (c == L' ' || c == L'\t' || c == L'\r' || c == L'\n') return false;
        if (IsLearnPunct(c)) return false;
        if (c < L'0' || c > L'9') allDigit = false;
    }
    if (allDigit) return false;
    static const wchar_t* kStop[] = {
        L"然后", L"因为", L"所以", L"但是", L"这个", L"那个", L"我们", L"你们", L"他们",
        L"可以", L"就是", L"不是", L"一个", L"什么", L"怎么", L"没有", L"还是", L"已经",
        L"今天", L"明天", L"现在", L"时候", L"地方", L"东西", L"这样", L"那样", L"的话",
        L"一下", L"一点", L"一些", L"真的", L"好的", L"谢谢", L"你好", L"那个那个"
    };
    for (const wchar_t* w : kStop) if (s == w) return false;
    return true;
}

// 从「上一次上屏文本 lastEmitted」与「用户选中/改好的文本 selection」提取要学的词
inline std::wstring ExtractLearnedTerm(const std::wstring& lastEmitted, const std::wstring& selection) {
    std::wstring sel = StripLearnPunct(selection);
    if (sel.empty()) return L"";
    // 用户只是选中了原句的一部分、没改字：不学
    if (!lastEmitted.empty() && lastEmitted.find(sel) != std::wstring::npos) return L"";
    // 短选区（改好的词/短语，≤8 字且不是原句片段）：直接记住；更长的选区走 diff，避免把整句当词
    if (sel.size() <= 8) {
        return IsLearnableTerm(sel) ? sel : L"";
    }
    // 长选区：对上一次上屏文本做字符级 LCS diff，取选区里最长的新增片段
    std::wstring a = lastEmitted.substr(0, 600);
    std::wstring b = sel.substr(0, 600);
    size_t m = a.size(), n = b.size();
    if (m == 0) return IsLearnableTerm(sel) ? sel : L"";
    std::vector<std::vector<unsigned short>> dp(m + 1, std::vector<unsigned short>(n + 1, 0));
    for (size_t i = 1; i <= m; ++i) {
        for (size_t j = 1; j <= n; ++j) {
            if (a[i - 1] == b[j - 1]) dp[i][j] = (unsigned short)(dp[i - 1][j - 1] + 1);
            else dp[i][j] = std::max(dp[i - 1][j], dp[i][j - 1]);
        }
    }
    struct Run { std::wstring text; size_t startInB; };
    std::vector<Run> runs;
    std::wstring cur;
    size_t curEnd = 0;   // 当前 run 在 b 中的右端（不含）
    size_t i = m, j = n;
    auto flush = [&]() {
        if (cur.empty()) return;
        std::reverse(cur.begin(), cur.end());
        runs.push_back(Run{cur, curEnd - cur.size()});
        cur.clear();
    };
    while (i > 0 || j > 0) {
        if (i > 0 && j > 0 && a[i - 1] == b[j - 1]) {
            flush();
            --i; --j;
        } else if (j > 0 && (i == 0 || dp[i][j - 1] >= dp[i - 1][j])) {
            if (cur.empty()) curEnd = j;
            cur.push_back(b[j - 1]);
            --j;
        } else {
            --i;
        }
    }
    flush();
    std::wstring best;
    for (const auto& r : runs) {
        std::wstring t = StripLearnPunct(r.text);
        if (t.size() > best.size() && IsLearnableTerm(t)) best = t;
    }
    if (!best.empty()) return best;
    // 单字替换（如 红→洪）LCS 只会差 1 个字：取该字 + 右侧最多 2 个连续正文汉字组成词（洪金涛）
    for (const auto& r : runs) {
        std::wstring t = StripLearnPunct(r.text);
        if (t.size() != 1) continue;
        size_t idx = r.startInB;
        std::wstring cand;
        for (size_t k = idx; k < b.size() && cand.size() < 3; ++k) {
            wchar_t c = b[k];
            if (IsLearnPunct(c) || c == L' ' || c == L'\t' || c == L'\n') break;
            cand.push_back(c);
        }
        if (cand.size() >= 2 && IsLearnableTerm(cand) && a.find(cand) == std::wstring::npos) return cand;
    }
    return L"";
}

inline std::vector<std::wstring> SplitLearnLines(const std::wstring& text) {
    std::vector<std::wstring> out;
    size_t pos = 0;
    while (pos <= text.size()) {
        size_t nl = text.find(L'\n', pos);
        std::wstring line = (nl == std::wstring::npos) ? text.substr(pos) : text.substr(pos, nl - pos);
        pos = (nl == std::wstring::npos) ? text.size() + 1 : nl + 1;
        out.push_back(line);
    }
    return out;
}

// hotwords.txt：每行「原文=>替换成」；learned_hotwords.txt：每行一个词。两边都提取目标词，去重保序，最多 200 条。
inline std::vector<std::wstring> CollectHotwordTargets(const std::wstring& hotwordsText,
                                                       const std::wstring& learnedText) {
    std::vector<std::wstring> out;
    std::unordered_set<std::wstring> seen;
    auto add = [&](const std::wstring& raw) {
        std::wstring t = TrimLearnWs(raw);
        if (t.empty() || t[0] == L'#') return;
        if (out.size() >= 200) return;
        if (seen.insert(t).second) out.push_back(t);
    };
    for (const auto& line0 : SplitLearnLines(hotwordsText)) {
        std::wstring line = TrimLearnWs(line0);
        if (line.empty() || line[0] == L'#') continue;
        size_t arrow = line.find(L"=>");
        if (arrow == std::wstring::npos) continue;
        add(line.substr(arrow + 2));
    }
    for (const auto& line0 : SplitLearnLines(learnedText)) {
        std::wstring line = TrimLearnWs(line0);
        if (line.empty() || line[0] == L'#') continue;
        add(line);
    }
    return out;
}

// 把词表编码成 sherpa-onnx 热词文本（token 序列，空格分隔，一行一个短语）。
// 规则：每个字符必须是 token 表里的裸 token；标点/间隔符（· - _ /）忽略；缺任何一个字符则整词跳过。
inline std::wstring BuildHotwordsWide(const std::vector<std::wstring>& terms,
                                      const std::unordered_set<std::wstring>& vocab,
                                      int* skipped = nullptr) {
    std::wstring out;
    int skip = 0;
    for (const auto& raw : terms) {
        std::wstring t = StripLearnPunct(raw);
        if (t.empty()) continue;
        std::vector<wchar_t> toks;
        bool ok = true;
        for (wchar_t c : t) {
            if (c == L'·' || c == L'-' || c == L'_' || c == L'/' || c == L'.' || c == L' ') continue;
            if (c > 0xFFFF) { ok = false; break; }   // 词表均为 BMP token，非 BMP 跳过
            std::wstring k(1, c);
            if (vocab.find(k) == vocab.end()) { ok = false; break; }
            toks.push_back(c);
        }
        if (!ok || toks.empty()) { ++skip; continue; }
        for (size_t i = 0; i < toks.size(); ++i) {
            if (i) out.push_back(L' ');
            out.push_back(toks[i]);
        }
        out.push_back(L'\n');
    }
    if (skipped) *skipped = skip;
    return out;
}

}  // namespace xuyuan

#endif  // XUYUAN_LEARN_CORE_H
