// v3.3 P1 纯逻辑单元测试（Linux g++ 直接编跑）
// 编译： g++ -O2 -std=c++17 -I src/voiceime -I src/ime tests/test_voice_p1.cpp -o /tmp/test_voice_p1 && /tmp/test_voice_p1
#include "stream_core.h"
#include "cleanup_core.h"
#include "tool_candidates.h"

#include <iostream>
#include <string>
#include <vector>

using namespace xuyuan;

static int g_pass = 0, g_fail = 0;

static void Eq(const char* name, const std::wstring& got, const std::wstring& want) {
    if (got == want) { ++g_pass; return; }
    ++g_fail;
    std::cout << "FAIL [" << name << "]: got size " << got.size() << " want size " << want.size() << "\n";
}
static void Tr(const char* name, bool ok) {
    if (ok) { ++g_pass; return; }
    ++g_fail;
    std::cout << "FAIL [" << name << "]\n";
}

static void TestStream() {
    // 稳定前缀：跨两帧一致、保留最后一个字
    std::wstring committed;
    std::wstring prev, cur;
    std::vector<std::wstring> seq = {L"今", L"今天", L"今天天", L"今天天气", L"今天天气很", L"今天天气很好"};
    std::vector<std::wstring> sent;
    for (auto& s : seq) {
        std::wstring target = StableCommitTarget(prev, s, committed);
        if (!target.empty()) {
            Tr("stream-prefix-cont", target.compare(0, committed.size(), committed) == 0);
            sent.push_back(target.substr(committed.size()));
            committed = target;
        }
        prev = s;
    }
    // 至少已经流式上屏了一部分，且不包含最后一个字
    Tr("stream-committed-nonempty", !committed.empty());
    Tr("stream-keeps-last-char", committed.size() < std::wstring(L"今天天气很好").size());
    // 收尾对账：标点/热词不改动前缀 → 只补后缀
    {
        auto r = PlanFinalReconcile(committed, L"今天天气很好。");
        Tr("stream-final-prefix", r.backspaces == 0);
        Eq("stream-final-suffix", r.suffix, std::wstring(L"今天天气很好。").substr(committed.size()));
    }
    // 收尾对账：前缀被改写（如口语整理删掉「嗯」）→ 退格修正
    {
        auto r = PlanFinalReconcile(L"今天天气嗯", L"今天天气。");
        Tr("stream-reconcile-back", r.backspaces == 1);
        Eq("stream-reconcile-suffix", r.suffix, L"。");
        Tr("stream-backspace-emoji", CountBackspaces(L"😊好") == 2);
        auto sp = PlanFinalReconcile(L"😊好", L"😄好");
        Tr("stream-reconcile-surrogate-back", sp.backspaces == 2);
        Eq("stream-reconcile-surrogate-suffix", sp.suffix, L"😄好");
    }
    // 英文单词中间不断开
    {
        std::wstring t = StableCommitTarget(L"hello wor", L"hello world", L"");
        Eq("stream-ascii-word", t, L"hello ");
    }
    // 已上屏前缀被改写时不再继续流式
    Eq("stream-diverged", StableCommitTarget(L"abcx", L"abcy", L"abc"), L"");
    // 前缀一致不重复提交
    Eq("stream-no-dup", StableCommitTarget(L"你好", L"你好", L"你好"), L"");
}

static void TestCleanup() {
    bool ch = false;
    Eq("clean-leading-fillers", CleanupSpokenText(L"嗯，今天天气不错", &ch), L"今天天气不错");
    Tr("clean-leading-changed", ch);
    Eq("clean-eng-eng", CleanupSpokenText(L"呃那个，我们走吧"), L"我们走吧");
    Eq("clean-stutter3", CleanupSpokenText(L"我我我觉得可以"), L"我觉得可以");
    Eq("clean-stutter-phrase", CleanupSpokenText(L"这个这个这个方案不错"), L"这个方案不错");
    Eq("clean-keep-demo", CleanupSpokenText(L"我觉得那个问题不大"), L"我觉得那个问题不大");
    Eq("clean-keep-jiushi", CleanupSpokenText(L"就是我想问一下"), L"就是我想问一下");
    Eq("clean-keep-kan", CleanupSpokenText(L"我看看这个"), L"我看看这个");
    Eq("clean-keep-haha", CleanupSpokenText(L"哈哈哈太好笑了"), L"哈哈哈太好笑了");
    Eq("clean-correct", CleanupSpokenText(L"不对，改成明天下午三点开会"), L"明天下午三点开会");
    Eq("clean-correct-last", CleanupSpokenText(L"今天下午三点，不对，改成明天上午十点"), L"明天上午十点");
    Eq("clean-correct-no-content", CleanupSpokenText(L"不对，改成"), L"不对，改成");
    Eq("clean-sentence-lead", CleanupSpokenText(L"我们先说第一点。嗯，第二点更重要"), L"我们先说第一点。第二点更重要");
    Eq("clean-tidy-punct", CleanupSpokenText(L"好的，，我们走"), L"好的，我们走");
    Eq("clean-empty", CleanupSpokenText(L"   ", &ch), L"");
}

static SYSTEMTIME MakeNow() {
    SYSTEMTIME st{};
    st.wYear = 2026; st.wMonth = 12; st.wDay = 31; st.wHour = 10; st.wMinute = 45; st.wDayOfWeek = 4;
    return st;
}

static void TestTools() {
    SYSTEMTIME now = MakeNow();
    std::vector<std::wstring> out;
    int consumed = 0;
    Tr("calc", ToolEvaluateBeforeCaret(L"2200+167+15=", now, out, consumed) && !out.empty() && out[0] == L"2382");
    Tr("calc-consumed", consumed == 12);
    Tr("calc-prec", ToolEvaluateBeforeCaret(L"计算2+3*4=", now, out, consumed) && out[0] == L"14" && consumed == 6);
    Tr("calc-paren", ToolEvaluateBeforeCaret(L"(2+3)*4=", now, out, consumed) && out[0] == L"20");
    Tr("calc-div", ToolEvaluateBeforeCaret(L"7/2=", now, out, consumed) && out[0] == L"3.5");
    Tr("calc-div0", !ToolEvaluateBeforeCaret(L"1/0=", now, out, consumed));
    Tr("calc-not-expr", !ToolEvaluateBeforeCaret(L"hello=", now, out, consumed));
    Tr("calc-plain-number", !ToolEvaluateBeforeCaret(L"12345=", now, out, consumed));

    Tr("unit-km", ToolEvaluateBeforeCaret(L"100km=", now, out, consumed) && !out.empty() && out[0].find(L"62.1371") != std::wstring::npos && out[0].find(L"mi") != std::wstring::npos);
    Tr("unit-km-consumed", consumed == 6);
    Tr("unit-kg", ToolEvaluateBeforeCaret(L"5kg=", now, out, consumed) && !out.empty() && out[0].find(L"10") == 0 && out[0].find(L"斤") != std::wstring::npos);
    Tr("unit-temp", ToolEvaluateBeforeCaret(L"36c=", now, out, consumed) && !out.empty() && out[0].find(L"96.8") != std::wstring::npos && out[0].find(L"°F") != std::wstring::npos);
    Tr("unit-data", ToolEvaluateBeforeCaret(L"2gb=", now, out, consumed) && !out.empty() && out[0].find(L"MB") != std::wstring::npos);
    Tr("unit-time", ToolEvaluateBeforeCaret(L"90min=", now, out, consumed) && !out.empty() && out[0].find(L"1.5") == 0 && out[0].find(L"h") != std::wstring::npos);
    Tr("unit-bad", !ToolEvaluateBeforeCaret(L"100xyz=", now, out, consumed));

    Tr("date", ToolEvaluateBeforeCaret(L"date=", now, out, consumed) && out[0] == L"2026-12-31");
    Tr("time", ToolEvaluateBeforeCaret(L"time=", now, out, consumed) && out[0] == L"10:45");
    Tr("now", ToolEvaluateBeforeCaret(L"now=", now, out, consumed) && out[0] == L"2026-12-31 10:45");
    Tr("week", ToolEvaluateBeforeCaret(L"week=", now, out, consumed) && out[0] == L"星期四");
    Tr("date-newline", ToolEvaluateBeforeCaret(L"前文\ndate=", now, out, consumed) && out[0] == L"2026-12-31" && consumed == 5);

    auto py = ToolCandidatesForPinyin(L"rq", now);
    Tr("py-rq", py.size() == 1 && py[0] == L"2026-12-31");
    py = ToolCandidatesForPinyin(L"sj", now);
    Tr("py-sj", py.size() == 1 && py[0] == L"10:45");
    py = ToolCandidatesForPinyin(L"weixiao", now);
    Tr("py-emoji", py.size() == 1 && py[0] == L"😊");
    py = ToolCandidatesForPinyin(L"wenhao", now);
    Tr("py-punct", py.size() == 1 && py[0] == L"？");
    py = ToolCandidatesForPinyin(L"nihao", now);
    Tr("py-none", py.empty());
}

int main() {
    TestStream();
    TestCleanup();
    TestTools();
    std::cout << (g_fail == 0 ? "ALL PASS" : "SOME FAILED") << ": " << g_pass << " passed, " << g_fail << " failed\n";
    return g_fail == 0 ? 0 : 1;
}
