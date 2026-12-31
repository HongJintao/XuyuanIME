// XuyuanIME v3.2 语音标点判定引擎（纯标准 C++，不依赖 Win32，可在 Linux 单测）
//
// 设计目标：ASR 流式中文模型本身不出标点，按语义规则在本地离线补全：
//   - punctuate：完整标点（逗号 / 句号 / 问号 / 感叹号 / 顿号 / 分号）
//   - sentence ：仅句末标点（问句→？ 感叹→！ 其余→。；英文/数字结尾用半角）
//   - space    ：空格代替标点（先按完整模式判定，再把中文标点换成空格）
//   - off      ：不自动加标点
//
// 规则保持保守：只在连接词前、语气词后、时间/条件短语后加逗号；不拆英文单词/URL/数字。
#ifndef XUYUAN_PUNCT_ENGINE_H
#define XUYUAN_PUNCT_ENGINE_H

#include <string>
#include <vector>
#include <cwctype>
#include <cwchar>
#include <algorithm>

namespace xuyuan {

enum class PunctMode { Full = 0, Sentence = 1, Space = 2, Off = 3 };

inline std::wstring TrimPunctWs(const std::wstring& in) {
    size_t a = 0, b = in.size();
    while (a < b && (in[a] == L' ' || in[a] == L'\t' || in[a] == L'\r' || in[a] == L'\n')) ++a;
    while (b > a && (in[b - 1] == L' ' || in[b - 1] == L'\t' || in[b - 1] == L'\r' || in[b - 1] == L'\n')) --b;
    return in.substr(a, b - a);
}

// 解析 config.ini 的 punct_mode；兼容旧字段 auto_punct（1→full 新默认，0→off）
inline PunctMode ParsePunctMode(const std::wstring& raw, bool legacyAutoPunct) {
    std::wstring s;
    for (wchar_t c : raw) {
        if (c == L' ' || c == L'\t' || c == L'\r' || c == L'\n') continue;
        s.push_back((wchar_t)towlower(c));
    }
    if (s == L"full" || s == L"all") return PunctMode::Full;
    if (s == L"sentence" || s == L"auto" || s == L"end") return PunctMode::Sentence;
    if (s == L"space" || s == L"spaces") return PunctMode::Space;
    if (s == L"off" || s == L"none" || s == L"0") return PunctMode::Off;
    return legacyAutoPunct ? PunctMode::Full : PunctMode::Off;
}

inline const wchar_t* PunctModeName(PunctMode m) {
    switch (m) {
        case PunctMode::Full: return L"full";
        case PunctMode::Sentence: return L"sentence";
        case PunctMode::Space: return L"space";
        default: return L"off";
    }
}

inline bool IsCjkPunct(wchar_t c) {
    switch (c) {
        case L'，': case L'。': case L'！': case L'？': case L'、':
        case L'；': case L'：': case L'…':
            return true;
        default:
            return false;
    }
}

inline bool IsSentencePunct(wchar_t c) {
    return c == L'。' || c == L'！' || c == L'？' || c == L'…' ||
           c == L'.' || c == L'!' || c == L'?' || c == L'\n';
}

inline bool IsAnyPunctForGuard(wchar_t c) {
    if (IsCjkPunct(c)) return true;
    switch (c) {
        case L',': case L';': case L':': case L'.': case L'!': case L'?':
        case L'（': case L'）': case L'(': case L')': case L'“': case L'”':
        case L'"': case L'‘': case L'’': case L'《': case L'》': case L'【': case L'】':
        case L'—': case L'-':
            return true;
        default:
            return false;
    }
}

inline bool IsAsciiAlnumW(wchar_t c) {
    return (c >= L'0' && c <= L'9') || (c >= L'A' && c <= L'Z') || (c >= L'a' && c <= L'z');
}

// 句末以英文单词/数字/右括号等 ASCII 结尾时，用半角标点；中文句子里夹的单个字母（如「最后做C」）仍用全角
inline bool EndsWithAsciiWord(const std::wstring& s) {
    if (s.empty()) return false;
    wchar_t last = s.back();
    if (last == L')' || last == L']' || last == L'%') return true;
    if (!IsAsciiAlnumW(last)) return false;
    size_t i = s.size();
    while (i > 0 && IsAsciiAlnumW(s[i - 1])) --i;
    size_t len = s.size() - i;
    if (len >= 2) return true;
    return i == 0;   // 整串只有一个字符（如 "5"）
}

inline bool EndsWithCjkPunct(const std::wstring& s) {
    return !s.empty() && IsCjkPunct(s.back());
}

inline bool EndsWithSentencePunct(const std::wstring& s) {
    return !s.empty() && IsSentencePunct(s.back());
}

// 问句判定：句末语气词 / 正反问 / A-not-A 常见结构（保守，避免把「为什么」陈述句误判）
inline bool EndsLikeQuestion(const std::wstring& s) {
    if (s.empty()) return false;
    wchar_t last = s.back();
    if (last == L'吗' || last == L'嘛' || last == L'么' || last == L'呢') return true;
    // 「…没有」：排除「我没有 / 他没有 / 都没有 / 还没有」等陈述结尾
    if (s.size() >= 4 && s.compare(s.size() - 2, 2, L"没有") == 0) {
        wchar_t before = s[s.size() - 3];
        const std::wstring skip = L"我你他她它这那也都就还又才刚";
        if (skip.find(before) == std::wstring::npos) return true;
    }
    // 「你去不 / 他吃没」这类省略式正反问：末字 不/没 且前面不是常见副词
    if (s.size() >= 3 && (last == L'不' || last == L'没')) {
        wchar_t before = s[s.size() - 2];
        const std::wstring skip = L"可就要才还也都又并";
        if (skip.find(before) == std::wstring::npos && before != L' ' ) return true;
    }
    // 「去不去 / 吃没吃」：末字与倒数第三字相同，中间是 不/没
    if (s.size() >= 3 && (s[s.size() - 2] == L'不' || s[s.size() - 2] == L'没') &&
        s[s.size() - 3] == s[s.size() - 1]) return true;
    // 常见正反问短语结尾
    static const wchar_t* kQ[] = {
        L"是不是", L"能不能", L"可不可以", L"要不要", L"对不对", L"好不好",
        L"行不行", L"有没有", L"会不会", L"该不该", L"值不值得", L"知不知道",
        L"怎么样", L"怎么办", L"如何", L"多少", L"几点", L"几号", L"哪里", L"哪儿",
        L"谁", L"对不对", L"行吗", L"可以吗", L"好吗"
    };
    for (const wchar_t* q : kQ) {
        size_t n = wcslen(q);
        if (s.size() >= n && s.compare(s.size() - n, n, q) == 0) return true;
    }
    return false;
}

// 感叹判定：句末感叹语气词，或常见强语气短语（短句才启用，避免长文误判）
inline bool EndsLikeExclamation(const std::wstring& s) {
    if (s.empty()) return false;
    wchar_t last = s.back();
    if (last == L'啊' || last == L'呀' || last == L'哇' || last == L'啦' || last == L'喽') return true;
    if (s.size() <= 24) {
        static const wchar_t* kEx[] = {
            L"太好了", L"太棒了", L"真棒", L"真不错", L"简直了", L"天哪", L"卧槽",
            L"好厉害", L"太厉害了", L"真厉害", L"太美了", L"太香了"
        };
        for (const wchar_t* e : kEx) {
            size_t n = wcslen(e);
            if (s.size() >= n && s.compare(s.size() - n, n, e) == 0) return true;
        }
    }
    return false;
}

// 给一段无标点文本补句末标点（保留原结尾若已是句末标点）
inline std::wstring AppendSentenceEnd(std::wstring s) {
    s = TrimPunctWs(s);
    if (s.empty()) return s;
    wchar_t last = s.back();
    if (IsSentencePunct(last)) return s;
    bool q = EndsLikeQuestion(s);
    bool ex = !q && EndsLikeExclamation(s);
    // 结尾是逗号/顿号/分号/冒号：替换成句末标点
    if (last == L'，' || last == L'、' || last == L'；' || last == L'：' ||
        last == L',' || last == L';' || last == L':') {
        s.pop_back();
        bool asc = EndsWithAsciiWord(s);
        if (EndsLikeQuestion(s)) { s += asc ? L'?' : L'？'; return s; }
        if (EndsLikeExclamation(s)) { s += asc ? L'!' : L'！'; return s; }
        s += asc ? L'.' : L'。';
        return s;
    }
    bool ascii = EndsWithAsciiWord(s);
    if (q) s += ascii ? L'?' : L'？';
    else if (ex) s += ascii ? L'!' : L'！';
    else s += ascii ? L'.' : L'。';
    return s;
}

// 候选连接词（在词前加逗号）。按长度从长到短匹配，避免「换句话说」被「换」干扰。
struct Connector { const wchar_t* word; bool semicolon; };
inline const std::vector<Connector>& CommaConnectors() {
    static const std::vector<Connector> k = {
        { L"换句话说", false }, { L"也就是说", false }, { L"与此同时", true },
        { L"但是", false }, { L"不过", false }, { L"可是", false }, { L"然而", false },
        { L"所以", false }, { L"因此", false }, { L"于是", false }, { L"然后", false },
        { L"接着", false }, { L"另外", false }, { L"此外", false }, { L"而且", false },
        { L"并且", false }, { L"因为", false }, { L"由于", false }, { L"如果", false },
        { L"要是", false }, { L"虽然", false }, { L"尽管", false }, { L"比如说", false },
        { L"比如", false }, { L"例如", false }, { L"首先", false }, { L"其次", false },
        { L"最后", false }, { L"总之", false }, { L"其实", false }, { L"当然", false },
        { L"反正", false }, { L"不然", false }, { L"否则", false },
    };
    return k;
}

inline bool IsPauseParticle(wchar_t c) {
    return c == L'呢' || c == L'吧' || c == L'啊' || c == L'呀' || c == L'嘛' || c == L'哦';
}

inline bool EndsWithClauseTail(const std::wstring& s, size_t endPos) {
    static const wchar_t* kTails[] = {
        L"的时候", L"之后", L"以后", L"之前", L"以前", L"的话", L"期间", L"方面"
    };
    size_t len = endPos + 1;
    for (const wchar_t* t : kTails) {
        size_t n = wcslen(t);
        if (len >= n && s.compare(len - n, n, t) == 0) {
            // 「……方面」只在后面还有内容时切，且不把「在…方面」当固定搭配强切
            return true;
        }
    }
    return false;
}

// 把「A和B以及C」中的第一个「和」改成顿号（仅在 以及 前、且两侧都短时）
inline std::wstring ApplyEnumerationComma(const std::wstring& in) {
    std::wstring s = in;
    size_t wz = s.find(L"以及", 0);
    if (wz == std::wstring::npos) return s;
    size_t clauseStart = 0;
    for (size_t i = wz; i > 0; --i) {
        if (IsCjkPunct(s[i - 1]) || s[i - 1] == L' ') { clauseStart = i; break; }
    }
    size_t he = s.rfind(L'和', wz);
    if (he == std::wstring::npos || he <= clauseStart || he >= wz) return s;
    size_t leftLen = he - clauseStart;
    size_t rightLen = wz - (he + 1);
    // 避开「和平 / 和谐 / 和蔼 / 和服 / 和解 …」等词
    if (he + 1 < s.size()) {
        wchar_t nx = s[he + 1];
        if (nx == L'平' || nx == L'谐' || nx == L'蔼' || nx == L'服' || nx == L'解') return s;
    }
    if (leftLen >= 1 && leftLen <= 8 && rightLen >= 1 && rightLen <= 6) s[he] = L'、';
    return s;
}

inline std::wstring ApplyFullPunctuationToLine(const std::wstring& raw) {
    std::wstring s = TrimPunctWs(raw);
    if (s.empty()) return s;
    // 已带正文标点（模型/用户带入）：保留原样，只修尾部的逗号并补句末
    bool hasExisting = false;
    for (wchar_t c : s) if (IsCjkPunct(c)) { hasExisting = true; break; }
    if (hasExisting) {
        if (EndsWithSentencePunct(s)) return s;
        return AppendSentenceEnd(s);
    }
    s = ApplyEnumerationComma(s);
    std::wstring out;
    out.reserve(s.size() + 16);
    const auto& conns = CommaConnectors();
    size_t n = s.size();
    for (size_t i = 0; i < n; ++i) {
        wchar_t c = s[i];
        bool insertedBefore = false;
        // 1) 连接词前加逗号（不在句首 / 不在已有标点后）
        if (i > 0 && !out.empty() && !IsAnyPunctForGuard(out.back()) && out.back() != L' ') {
            for (const auto& cn : conns) {
                size_t len = wcslen(cn.word);
                if (i + len <= n && s.compare(i, len, cn.word) == 0) {
                    // 例外：「不过分 / 不过度 / 不过于」是形容词，不切
                    if (wcscmp(cn.word, L"不过") == 0 && i + len < n &&
                        (s[i + len] == L'分' || s[i + len] == L'度' || s[i + len] == L'于')) break;
                    // 例外：「最后一班车 / 最后一次 / 最后一晚」等是定语，不切
                    if (wcscmp(cn.word, L"最后") == 0 && i + len < n &&
                        (s[i + len] == L'一' || s[i + len] == L'这' || s[i + len] == L'那')) break;
                    // 例外：「当然」后面接「而」时也可切；保持默认
                    out += cn.semicolon ? L'；' : L'，';
                    insertedBefore = true;
                    break;
                }
            }
        }
        (void)insertedBefore;
        out.push_back(c);
        // 2) 语气词后加逗号（后面还有内容）
        if (IsPauseParticle(c) && i + 1 < n) {
            wchar_t nx = s[i + 1];
            bool nounBar = (c == L'吧' && i > 0 &&
                            (s[i - 1] == L'酒' || s[i - 1] == L'网' || s[i - 1] == L'书' ||
                             s[i - 1] == L'茶' || s[i - 1] == L'王' || s[i - 1] == L'咖'));
            if (!nounBar && !IsAnyPunctForGuard(nx) && nx != L' ' && !IsAsciiAlnumW(nx)) {
                out += L'，';
            }
        }
        // 3) 「…的时候 / 之后 / 的话」等条件/时间短语后加逗号
        if (i > 0 && i + 1 < n) {
            wchar_t nx = s[i + 1];
            if (!IsAnyPunctForGuard(nx) && nx != L' ' && EndsWithClauseTail(s, i)) {
                if (out.empty() || !IsAnyPunctForGuard(out.back())) out += L'，';
            }
        }
    }
    return AppendSentenceEnd(out);
}

inline std::wstring ApplyPunctuationByMode(const std::wstring& input, PunctMode mode) {
    if (mode == PunctMode::Off) return input;
    // 按换行拆段，每段独立判定
    std::wstring result;
    size_t start = 0;
    while (start <= input.size()) {
        size_t nl = input.find(L'\n', start);
        std::wstring line = (nl == std::wstring::npos) ? input.substr(start) : input.substr(start, nl - start);
        line = TrimPunctWs(line);
        std::wstring judged;
        if (line.empty()) {
            judged.clear();
        } else if (mode == PunctMode::Sentence) {
            judged = AppendSentenceEnd(line);
        } else {
            judged = ApplyFullPunctuationToLine(line);
        }
        if (mode == PunctMode::Space && !judged.empty()) {
            std::wstring spaced;
            bool prevSpace = false;
            for (wchar_t c : judged) {
                if (IsCjkPunct(c)) {
                    if (!prevSpace) { spaced.push_back(L' '); prevSpace = true; }
                } else if (c == L' ') {
                    if (!prevSpace) { spaced.push_back(L' '); prevSpace = true; }
                } else {
                    spaced.push_back(c);
                    prevSpace = false;
                }
            }
            while (!spaced.empty() && spaced.back() == L' ') spaced.pop_back();
            // 空格代办句号：句末保留一个空格分隔下一句
            if (!spaced.empty()) spaced.push_back(L' ');
            judged = spaced;
        }
        if (nl == std::wstring::npos) {
            result += judged;
            break;
        }
        result += judged;
        result.push_back(L'\n');
        start = nl + 1;
    }
    return result;
}

}  // namespace xuyuan

#endif  // XUYUAN_PUNCT_ENGINE_H
