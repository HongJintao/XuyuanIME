// v3.2 P0 纯逻辑单元测试（Linux 直接 g++ 编译运行，不依赖 Windows/模型）
// 编译： g++ -O2 -std=c++17 -I src/voiceime tests/test_voice_core.cpp -o /tmp/test_voice_core && /tmp/test_voice_core
#include "punct_engine.h"
#include "learn_core.h"

#include <iostream>
#include <string>
#include <vector>

using namespace xuyuan;

static int g_fail = 0, g_pass = 0;

static std::string U8(const std::wstring& w) {
    std::string s;
    for (wchar_t c : w) {
        if (c < 0x80) s.push_back((char)c);
        else if (c < 0x800) { s.push_back((char)(0xC0 | (c >> 6))); s.push_back((char)(0x80 | (c & 0x3F))); }
        else { s.push_back((char)(0xE0 | (c >> 12))); s.push_back((char)(0x80 | ((c >> 6) & 0x3F))); s.push_back((char)(0x80 | (c & 0x3F))); }
    }
    return s;
}

static void CheckEq(const char* name, const std::wstring& got, const std::wstring& want) {
    if (got == want) { ++g_pass; return; }
    ++g_fail;
    std::cout << "FAIL [" << name << "]\n  got : " << U8(got) << "\n  want: " << U8(want) << "\n";
}
static void CheckTrue(const char* name, bool ok) {
    if (ok) { ++g_pass; return; }
    ++g_fail;
    std::cout << "FAIL [" << name << "]\n";
}

static std::wstring Full(const std::wstring& s) { return ApplyPunctuationByMode(s, PunctMode::Full); }
static std::wstring Sent(const std::wstring& s) { return ApplyPunctuationByMode(s, PunctMode::Sentence); }
static std::wstring Space(const std::wstring& s) { return ApplyPunctuationByMode(s, PunctMode::Space); }
static std::wstring Off(const std::wstring& s) { return ApplyPunctuationByMode(s, PunctMode::Off); }

static void TestPunct() {
    // 模式解析 + 兼容旧 auto_punct
    CheckTrue("parse full", ParsePunctMode(L"Full", false) == PunctMode::Full);
    CheckTrue("parse space", ParsePunctMode(L" space ", false) == PunctMode::Space);
    CheckTrue("parse off legacy1", ParsePunctMode(L"", true) == PunctMode::Full);
    CheckTrue("parse off legacy0", ParsePunctMode(L"", false) == PunctMode::Off);

    // 句末标点
    CheckEq("question-ma", Full(L"今天天气怎么样"), L"今天天气怎么样？");
    CheckEq("question-le-ma", Full(L"你吃饭了吗"), L"你吃饭了吗？");
    CheckEq("question-meiyou", Full(L"你作业写完没有"), L"你作业写完没有？");
    CheckEq("statement-meiyou", Full(L"我没有"), L"我没有。");
    CheckEq("question-AB-not-A", Full(L"你去不去"), L"你去不去？");
    CheckEq("exclaim-le", Full(L"太好了"), L"太好了！");
    CheckEq("exclaim-a-mid", Full(L"你好啊今天真开心"), L"你好啊，今天真开心。");
    CheckEq("plain-end", Full(L"你好世界"), L"你好世界。");
    CheckEq("already-punct", Full(L"已经结束了。"), L"已经结束了。");

    // 连接词 + 停顿词语气词 + 时间条件短语
    CheckEq("connector-ranhou", Full(L"我今天要去超市买牛奶和鸡蛋然后回家做饭"), L"我今天要去超市买牛奶和鸡蛋，然后回家做饭。");
    CheckEq("connector-yinwei-suoyi", Full(L"因为下雨所以我们不出门了"), L"因为下雨，所以我们不出门了。");
    CheckEq("particle-ne", Full(L"今天呢我们去吃饭"), L"今天呢，我们去吃饭。");
    CheckEq("particle-ba", Full(L"好吧我们走"), L"好吧，我们走。");
    CheckEq("tail-de-shihou", Full(L"下班的时候记得带伞"), L"下班的时候，记得带伞。");
    CheckEq("seq-first-second", Full(L"首先要做A其次要做B最后要做C"), L"首先要做A，其次要做B，最后要做C。");
    CheckEq("no-split-zuihou-dingyu", Full(L"我赶上了最后一班车"), L"我赶上了最后一班车。");

    // 顿号
    CheckEq("enum-he-yiji", Full(L"我买了苹果和香蕉以及橘子"), L"我买了苹果、香蕉以及橘子。");
    // 「和平」不被拆成顿号
    {
        std::wstring r = Full(L"和平与发展以及安全都很重要");
        CheckTrue("no-split-heping", r.find(L"平、") == std::wstring::npos && r.find(L"和平") == 0);
    }

    // 中英保护 / 英文句末
    CheckEq("mixed-en-end", Full(L"我用Claude写代码但是代码要review"), L"我用Claude写代码，但是代码要review.");
    CheckEq("pure-en", Full(L"open the meeting notes"), L"open the meeting notes.");
    CheckEq("no-split-bu-guofen", Full(L"这个不过分"), L"这个不过分。");
    CheckEq("no-split-jiuba", Full(L"我们去酒吧坐坐"), L"我们去酒吧坐坐。");

    // 已有标点：保留正文，只补句末
    CheckEq("existing-mid", Full(L"这是第一句，这是第二句"), L"这是第一句，这是第二句。");
    CheckEq("existing-trailing-comma", Full(L"这是第一句，"), L"这是第一句。");

    // 仅句末模式
    CheckEq("sent-q", Sent(L"今天天气怎么样"), L"今天天气怎么样？");
    CheckEq("sent-en", Sent(L"hello world"), L"hello world.");
    CheckEq("sent-keep", Sent(L"已经结束了。"), L"已经结束了。");

    // 关闭模式
    CheckEq("off", Off(L"今天天气怎么样"), L"今天天气怎么样");

    // 空格代标点
    CheckEq("space-plain", Space(L"今天天气怎么样"), L"今天天气怎么样 ");
    CheckEq("space-mid", Space(L"我去超市然后回家"), L"我去超市 然后回家 ");

    // 多行
    CheckEq("multiline", Full(L"你好吗\n我很好"), L"你好吗？\n我很好。");
}

static void TestLearn() {
    std::wstring last = L"我想去红金涛的办公室开会。";
    CheckEq("learn-short", ExtractLearnedTerm(last, L"洪金涛"), L"洪金涛");
    CheckEq("learn-same", ExtractLearnedTerm(last, L"红金涛"), L"");
    CheckEq("learn-stopword", ExtractLearnedTerm(last, L"然后"), L"");
    CheckEq("learn-too-short", ExtractLearnedTerm(last, L"的"), L"");
    CheckEq("learn-empty-last", ExtractLearnedTerm(L"", L"许愿输入法"), L"许愿输入法");
    // 长选区：整句重选，从中 diff 出改后的名字
    std::wstring sel = L"我想去洪金涛的办公室开会。";
    CheckEq("learn-long-diff", ExtractLearnedTerm(last, sel), L"洪金涛");
    CheckTrue("learnable-ok", IsLearnableTerm(L"洪金涛"));
    CheckTrue("learnable-reject-digit", !IsLearnableTerm(L"12345"));

    std::wstring hw = L"# comment\n小狼豪=>小狼毫\nvoice ime=>VoiceIME\n";
    std::wstring learned = L"# learned\n洪金涛\n小狼毫\n";
    auto terms = CollectHotwordTargets(hw, learned);
    CheckTrue("targets-count", terms.size() == 3);
    CheckTrue("targets-order", terms.size() == 3 && terms[0] == L"小狼毫" && terms[1] == L"VoiceIME" && terms[2] == L"洪金涛");

    std::unordered_set<std::wstring> vocab;
    for (wchar_t c : std::wstring(L"小狼毫")) vocab.insert(std::wstring(1, c));
    // VoiceIME 的字符不在词表 → 跳过；洪金涛的 洪/涛 不在词表 → 跳过
    int skipped = -1;
    std::wstring buf = BuildHotwordsWide(terms, vocab, &skipped);
    CheckEq("bias-encode", buf, L"小 狼 毫\n");
    CheckTrue("bias-skipped", skipped == 2);

    std::unordered_set<std::wstring> vocab2 = vocab;
    vocab2.insert(L"洪"); vocab2.insert(L"涛"); vocab2.insert(L"金");
    std::wstring buf2 = BuildHotwordsWide(terms, vocab2, &skipped);
    CheckEq("bias-encode-2", buf2, L"小 狼 毫\n洪 金 涛\n");
}

int main() {
    TestPunct();
    TestLearn();
    std::cout << (g_fail == 0 ? "ALL PASS" : "SOME FAILED") << ": " << g_pass << " passed, " << g_fail << " failed\n";
    return g_fail == 0 ? 0 : 1;
}
