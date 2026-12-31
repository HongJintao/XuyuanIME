// v3.3 P1-3：联想栏小工具候选（纯规则、本地、零成本；不依赖 Win32，可在 Linux 单测）
// - 行内计算：光标前 "2200+167+15=" → 2382
// - 单位换算："100km=" → 62.1371 mi / 100000 m ...；"36c=" → 96.8 °F；"5kg=" → 10 斤
// - 日期时间："date=" / "time=" / "now=" / "week="（以及在拼音候选里 rq/sj/xq）
// - emoji / 标点候选：拼音精确命中（weixiao → 😊、wenhao → ？）
#pragma once
#ifdef _WIN32
#include <windows.h>
#else
typedef unsigned short WORD;
struct SYSTEMTIME {
    WORD wYear, wMonth, wDayOfWeek, wDay, wHour, wMinute, wSecond, wMilliseconds;
};
#endif
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cwchar>
#include <string>
#include <vector>

namespace xuyuan {

inline std::wstring ToolLower(std::wstring s) {
    for (auto& c : s) if (c >= L'A' && c <= L'Z') c = (wchar_t)(c - L'A' + L'a');
    return s;
}

inline std::wstring ToolTrim(const std::wstring& s) {
    size_t a = 0, b = s.size();
    while (a < b && (s[a] == L' ' || s[a] == L'\t' || s[a] == L'\r' || s[a] == L'\n')) ++a;
    while (b > a && (s[b - 1] == L' ' || s[b - 1] == L'\t' || s[b - 1] == L'\r' || s[b - 1] == L'\n')) --b;
    return s.substr(a, b - a);
}

inline std::wstring ToolFormatNumber(double v, int sig = 7) {
    if (!std::isfinite(v) || std::fabs(v) > 1e15) return L"";
    if (std::fabs(v) < 1e-12) v = 0.0;
    wchar_t buf[64];
    swprintf(buf, 64, L"%.*g", sig, v);
    std::wstring s = buf;
    // 指数形式的 e+06 保持原样即可；去掉 -0
    if (s == L"-0") s = L"0";
    return s;
}

inline bool ToolIsSpace(wchar_t c) { return c == L' ' || c == L'\t' || c == L'\r' || c == L'\n'; }

struct ToolMathParser {
    const std::wstring& s;
    size_t p = 0;
    bool ok = true;
    explicit ToolMathParser(const std::wstring& src) : s(src) {}
    void Skip() { while (p < s.size() && ToolIsSpace(s[p])) ++p; }
    double ParseExpr() {
        double v = ParseTerm();
        for (;;) {
            Skip();
            if (p < s.size() && s[p] == L'+') { ++p; v += ParseTerm(); }
            else if (p < s.size() && s[p] == L'-') { ++p; v -= ParseTerm(); }
            else break;
        }
        return v;
    }
    double ParseTerm() {
        double v = ParseFactor();
        for (;;) {
            Skip();
            if (p < s.size() && (s[p] == L'*' || s[p] == L'×')) { ++p; v *= ParseFactor(); }
            else if (p < s.size() && (s[p] == L'/' || s[p] == L'÷')) {
                ++p;
                double d = ParseFactor();
                if (std::fabs(d) < 1e-15) { ok = false; return 0; }
                v /= d;
            } else break;
        }
        return v;
    }
    double ParseFactor() {
        Skip();
        if (p >= s.size()) { ok = false; return 0; }
        if (s[p] == L'+') { ++p; return ParseFactor(); }
        if (s[p] == L'-') { ++p; return -ParseFactor(); }
        if (s[p] == L'(') {
            ++p;
            double v = ParseExpr();
            Skip();
            if (p >= s.size() || s[p] != L')') { ok = false; return 0; }
            ++p;
            return v;
        }
        double v = ParseNumber();
        if (!ok) return 0;
        Skip();
        if (p < s.size() && s[p] == L'%') { ++p; v /= 100.0; }
        return v;
    }
    double ParseNumber() {
        Skip();
        size_t st = p;
        bool dot = false;
        while (p < s.size() && ((s[p] >= L'0' && s[p] <= L'9') || (s[p] == L'.' && !dot))) {
            if (s[p] == L'.') dot = true;
            ++p;
        }
        if (p == st) { ok = false; return 0; }
        std::wstring num = s.substr(st, p - st);
        return wcstod(num.c_str(), nullptr);
    }
};

inline bool ToolEvalMath(const std::wstring& expr, double& out) {
    ToolMathParser ps(expr);
    out = ps.ParseExpr();
    ps.Skip();
    return ps.ok && ps.p == expr.size() && std::isfinite(out);
}

struct ToolUnit {
    const wchar_t* name;
    int kind;      // 0 长度(m) 1 重量(kg) 2 温度 3 数据(byte) 4 时间(s)
    double factor;
};

inline const std::vector<ToolUnit>& ToolUnits() {
    static const std::vector<ToolUnit> kUnits = {
        {L"km", 0, 1000.0}, {L"m", 0, 1.0}, {L"cm", 0, 0.01}, {L"mm", 0, 0.001},
        {L"mi", 0, 1609.344}, {L"ft", 0, 0.3048}, {L"in", 0, 0.0254},
        {L"里", 0, 500.0}, {L"公里", 0, 1000.0}, {L"米", 0, 1.0}, {L"厘米", 0, 0.01},
        {L"kg", 1, 1.0}, {L"g", 1, 0.001}, {L"斤", 1, 0.5}, {L"两", 1, 0.05},
        {L"lb", 1, 0.45359237}, {L"oz", 1, 0.028349523},
        {L"kb", 3, 1024.0}, {L"mb", 3, 1048576.0}, {L"gb", 3, 1073741824.0}, {L"tb", 3, 1099511627776.0},
        {L"s", 4, 1.0}, {L"sec", 4, 1.0}, {L"min", 4, 60.0}, {L"h", 4, 3600.0}, {L"hour", 4, 3600.0},
        {L"day", 4, 86400.0}, {L"天", 4, 86400.0}, {L"小时", 4, 3600.0}, {L"分钟", 4, 60.0},
    };
    return kUnits;
}

inline bool ToolUnitLookup(const std::wstring& rawName, ToolUnit& out) {
    std::wstring n = ToolLower(rawName);
    for (const auto& u : ToolUnits()) {
        std::wstring un = ToolLower(u.name);
        if (n == un) { out = u; return true; }
    }
    return false;
}

inline std::wstring ToolFormatWithUnit(double v, const std::wstring& unit) {
    std::wstring num = ToolFormatNumber(v);
    if (num.empty()) return L"";
    return num + L" " + unit;
}

// 解析 "数字+单位"（如 100km / 36c / 5kg / 2GB），返回可展示的换算候选
inline bool ToolConvertUnit(const std::wstring& core, std::vector<std::wstring>& out) {
    std::wstring s = ToolTrim(core);
    if (s.empty() || s.size() > 32) return false;
    // 从末尾拆出单位字母/汉字（最多 4 个字符）
    size_t i = s.size();
    while (i > 0) {
        wchar_t c = s[i - 1];
        bool isAlpha = (c >= L'a' && c <= L'z') || (c >= L'A' && c <= L'Z');
        bool isCn = c >= 0x4E00 && c <= 0x9FFF;
        if (!isAlpha && !isCn) break;
        if (s.size() - i >= 4) break;
        --i;
    }
    if (i == s.size()) return false;
    std::wstring numPart = ToolTrim(s.substr(0, i));
    std::wstring unitPart = s.substr(i);
    if (numPart.empty()) return false;
    double val = 0;
    if (!ToolEvalMath(numPart, val)) return false;
    std::wstring low = ToolLower(unitPart);
    // 温度：c / ℃ / °c / f / ℉ / k
    if (low == L"c" || low == L"℃" || low == L"°c") {
        out.push_back(ToolFormatWithUnit(val * 9.0 / 5.0 + 32.0, L"°F"));
        out.push_back(ToolFormatWithUnit(val + 273.15, L"K"));
        return true;
    }
    if (low == L"f" || low == L"℉" || low == L"°f") {
        out.push_back(ToolFormatWithUnit((val - 32.0) * 5.0 / 9.0, L"°C"));
        out.push_back(ToolFormatWithUnit((val - 32.0) * 5.0 / 9.0 + 273.15, L"K"));
        return true;
    }
    if (low == L"k" && val > 0) {
        double c = val - 273.15;
        out.push_back(ToolFormatWithUnit(c, L"°C"));
        out.push_back(ToolFormatWithUnit(c * 9.0 / 5.0 + 32.0, L"°F"));
        return true;
    }
    ToolUnit u{};
    if (!ToolUnitLookup(unitPart, u)) return false;
    // 常见目标单位（按场景排序，最多 3 个）
    static const wchar_t* kTargets[5][4] = {
        {L"mi", L"m", L"里", nullptr},
        {L"斤", L"lb", L"g", nullptr},
        {nullptr},
        {L"MB", L"GB", L"KB", nullptr},
        {L"min", L"h", L"s", nullptr},
    };
    if (u.kind == 2) return false;
    double base = val * u.factor;
    for (const wchar_t** t = kTargets[u.kind]; *t; ++t) {
        if (ToolLower(*t) == low) continue;
        ToolUnit tu{};
        if (!ToolUnitLookup(*t, tu) || tu.kind != u.kind) continue;
        out.push_back(ToolFormatWithUnit(base / tu.factor, *t));
        if (out.size() >= 3) break;
    }
    return !out.empty();
}

// v3.4 P2-5：日期差（如 2026-12-31 - 2026-01-01= → 364 天 / 52 周 0 天）
inline bool ToolParseDate(const std::wstring& raw, int& y, int& m, int& d) {
    std::wstring s = ToolTrim(raw);
    if (s.empty()) return false;
    // 允许 YYYY-MM-DD / YYYY/MM/DD / YYYY.MM.DD / YYYY年M月D日
    std::wstring digits;
    int parts[3] = {0, 0, 0};
    int np = 0;
    size_t i = 0;
    while (i < s.size() && np < 3) {
        size_t j = i;
        while (j < s.size() && s[j] >= L'0' && s[j] <= L'9') ++j;
        if (j == i) return false;
        parts[np++] = (int)wcstol(s.substr(i, j - i).c_str(), nullptr, 10);
        i = j;
        if (np < 3) {
            if (i >= s.size()) return false;
            wchar_t sep = s[i];
            if (sep != L'-' && sep != L'/' && sep != L'.' && sep != L'年' && sep != L'月') return false;
            ++i;
            if (sep == L'年' && i < s.size() && s[i] == L'月') ++i;   // 2026年月? 防御
        }
    }
    if (np != 3) return false;
    // 末尾允许「日」字
    if (i < s.size()) {
        if (!(i + 1 == s.size() && s[i] == L'日')) return false;
    }
    y = parts[0]; m = parts[1]; d = parts[2];
    if (y < 1900 || y > 2200 || m < 1 || m > 12 || d < 1 || d > 31) return false;
    static const int kDays[12] = {31,28,31,30,31,30,31,31,30,31,30,31};
    int dim = kDays[m - 1];
    bool leap = (y % 4 == 0 && y % 100 != 0) || (y % 400 == 0);
    if (m == 2 && leap) dim = 29;
    return d <= dim;
}

inline long long ToolDaysFromCivil(int y, int m, int d) {
    // Howard Hinnant 的 days_from_civil 算法：1970-01-01 → 0
    y -= (m <= 2) ? 1 : 0;
    const long long era = (y >= 0 ? y : y - 399) / 400;
    const unsigned yoe = (unsigned)(y - era * 400);
    const unsigned doy = (unsigned)((153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1);
    const unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return era * 146097 + (long long)doe - 719468;
}

inline bool ToolDateDiff(const std::wstring& core, std::vector<std::wstring>& out) {
    // 找顶层减号（两侧为日期）
    size_t p = core.find(L'-');
    while (p != std::wstring::npos) {
        std::wstring left = ToolTrim(core.substr(0, p));
        std::wstring right = ToolTrim(core.substr(p + 1));
        int y1 = 0, m1 = 0, d1 = 0, y2 = 0, m2 = 0, d2 = 0;
        if (ToolParseDate(left, y1, m1, d1) && ToolParseDate(right, y2, m2, d2)) {
            long long days = ToolDaysFromCivil(y1, m1, d1) - ToolDaysFromCivil(y2, m2, d2);
            long long ad = days < 0 ? -days : days;
            wchar_t b[64];
            if (days < 0) swprintf(b, 64, L"-%lld 天", ad);
            else swprintf(b, 64, L"%lld 天", ad);
            out.push_back(b);
            swprintf(b, 64, L"%lld 周 %lld 天", ad / 7, ad % 7);
            out.push_back(b);
            return true;
        }
        p = core.find(L'-', p + 1);
    }
    return false;
}

inline std::wstring ToolWeekday(const SYSTEMTIME& st) {
    static const wchar_t* kNames[7] = {L"星期日", L"星期一", L"星期二", L"星期三", L"星期四", L"星期五", L"星期六"};
    return kNames[st.wDayOfWeek % 7];
}

inline std::wstring ToolToday(const SYSTEMTIME& st) {
    wchar_t b[32];
    swprintf(b, 32, L"%04d-%02d-%02d", st.wYear, st.wMonth, st.wDay);
    return b;
}

inline std::wstring ToolNowTime(const SYSTEMTIME& st) {
    wchar_t b[16];
    swprintf(b, 16, L"%02d:%02d", st.wHour, st.wMinute);
    return b;
}

// pinyin 精确触发：日期/时间/星期 + emoji + 标点
inline std::vector<std::wstring> ToolCandidatesForPinyin(const std::wstring& pinyin, const SYSTEMTIME& now) {
    std::vector<std::wstring> out;
    std::wstring p = ToolLower(pinyin);
    if (p == L"rq") out.push_back(ToolToday(now));
    else if (p == L"sj") out.push_back(ToolNowTime(now));
    else if (p == L"xq") out.push_back(ToolWeekday(now));

    static const struct { const wchar_t* py; const wchar_t* text; } kMap[] = {
        {L"weixiao", L"😊"}, {L"kaixin", L"😄"}, {L"gaoxing", L"😄"}, {L"haipa", L"😨"},
        {L"shengqi", L"😠"}, {L"liulei", L"😭"}, {L"dianzan", L"👍"}, {L"zan", L"👍"},
        {L"shengri", L"🎂"}, {L"huo", L"🔥"}, {L"xiexie", L"🙏"}, {L"xihuan", L"❤️"},
        {L"wenhao", L"？"}, {L"gantanhao", L"！"}, {L"douhao", L"，"}, {L"juhao", L"。"},
        {L"shengluehao", L"……"}, {L"jinghao", L"#"}, {L"shuangyinhao", L"“”"},
    };
    for (const auto& m : kMap) {
        if (p == m.py) { out.push_back(m.text); break; }
    }
    return out;
}

// 传输给 TextService：根据光标前文本（已包含刚按下的 '='）产出候选
// consumed：需要从光标前替换掉的 UTF-16 长度（包含结尾的 '='）
inline bool ToolEvaluateBeforeCaret(const std::wstring& beforeWithEq, const SYSTEMTIME& now,
                                    std::vector<std::wstring>& out, int& consumed) {
    out.clear();
    consumed = 0;
    std::wstring trimmedRight = beforeWithEq;
    while (!trimmedRight.empty() && ToolIsSpace(trimmedRight.back())) trimmedRight.pop_back();
    if (trimmedRight.empty() || trimmedRight.back() != L'=') return false;
    // 从最后一个换行后开始截取最多 96 个 UTF-16 单元
    size_t segStart = trimmedRight.find_last_of(L"\r\n");
    segStart = (segStart == std::wstring::npos) ? 0 : segStart + 1;
    std::wstring seg = trimmedRight.substr(segStart);
    if (seg.size() > 96) { seg = seg.substr(seg.size() - 96); }
    // 去掉结尾的 '=' 以及它前面的空格，得到 core（但 consumed 要包含 '='）
    size_t eqPos = seg.size() - 1;
    std::wstring core = seg.substr(0, eqPos);
    while (!core.empty() && ToolIsSpace(core.back())) core.pop_back();

    // 1) 日期/时间/星期关键字
    std::wstring key = ToolLower(ToolTrim(core));
    if (key == L"date" || key == L"日期" || key == L"rq") {
        out.push_back(ToolToday(now));
        consumed = (int)seg.size();
        return true;
    }
    if (key == L"time" || key == L"时间" || key == L"sj") {
        out.push_back(ToolNowTime(now));
        consumed = (int)seg.size();
        return true;
    }
    if (key == L"week" || key == L"星期" || key == L"xq") {
        out.push_back(ToolWeekday(now));
        consumed = (int)seg.size();
        return true;
    }
    if (key == L"now" || key == L"现在") {
        out.push_back(ToolToday(now) + L" " + ToolNowTime(now));
        consumed = (int)seg.size();
        return true;
    }

    // 2) 日期差（core 形如 2026-12-31 - 2026-01-01）
    if (ToolDateDiff(core, out)) {
        consumed = (int)seg.size();
        return true;
    }

    // 3) 单位换算（core = 数字+单位）
    if (ToolConvertUnit(core, out)) {
        consumed = (int)seg.size();
        return true;
    }

    // 3) 四则运算：从 core 末尾向前找合法的算术表达式起点
    static const std::wstring kAllowed = L"0123456789+-*/().% ";
    size_t start = core.size();
    while (start > 0) {
        wchar_t c = core[start - 1];
        if (kAllowed.find(c) == std::wstring::npos) break;
        --start;
    }
    std::wstring expr = ToolTrim(core.substr(start));
    if (expr.empty()) return false;
    bool hasDigit = false, hasOp = false;
    for (wchar_t c : expr) {
        if (c >= L'0' && c <= L'9') hasDigit = true;
        if (c == L'+' || c == L'-' || c == L'*' || c == L'/' || c == L'%' || c == L'(') hasOp = true;
    }
    if (!hasDigit || !hasOp) return false;
    double v = 0;
    if (!ToolEvalMath(expr, v)) return false;
    std::wstring rs = ToolFormatNumber(v);
    if (rs.empty()) return false;
    out.push_back(rs);
    consumed = (int)(seg.size() - start);
    return true;
}

} // namespace xuyuan
