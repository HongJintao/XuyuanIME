// v3.4 P2 纯逻辑单测：语音指令解析 + 日期差/工具扩展
#include <iostream>
#include <string>
#include <vector>
#include "voice_commands.h"
#include "tool_candidates.h"

static int g_pass = 0, g_fail = 0;
static std::wstring W(const char* s) {
    std::wstring w;
    for (const unsigned char* p = (const unsigned char*)s; *p; ++p) {
        if (*p < 0x80) w.push_back((wchar_t)*p);
        else if ((*p & 0xE0) == 0xC0) { w.push_back((wchar_t)((*p & 0x1F) << 6 | (p[1] & 0x3F))); ++p; }
        else if ((*p & 0xF0) == 0xE0) { w.push_back((wchar_t)((*p & 0x0F) << 12 | (p[1] & 0x3F) << 6 | (p[2] & 0x3F))); p += 2; }
    }
    return w;
}
static void Tr(const char* name, bool ok) {
    if (ok) { ++g_pass; return; }
    ++g_fail;
    std::cout << "FAIL [" << name << "]\n";
}
static void Eq(const char* name, const std::wstring& got, const std::wstring& want) {
    if (got == want) { ++g_pass; return; }
    ++g_fail;
    std::cout << "FAIL [" << name << "]: got size " << got.size() << " want size " << want.size() << "\n";
}

static void TestCommands() {
    using xuyuan::ParseVoiceCommand;
    using C = xuyuan::VoiceCommand;
    Tr("cmd-newline", ParseVoiceCommand(W("换行")) == C::NewLine);
    Tr("cmd-newline-punct", ParseVoiceCommand(W("换行。")) == C::NewLine);
    Tr("cmd-newline-space", ParseVoiceCommand(W("  换行  ")) == C::NewLine);
    Tr("cmd-enter", ParseVoiceCommand(W("回车")) == C::NewLine);
    Tr("cmd-paragraph", ParseVoiceCommand(W("新段落")) == C::NewParagraph);
    Tr("cmd-paragraph2", ParseVoiceCommand(W("另起一段！")) == C::NewParagraph);
    Tr("cmd-send", ParseVoiceCommand(W("发送")) == C::Send);
    Tr("cmd-send2", ParseVoiceCommand(W("发出")) == C::Send);
    Tr("cmd-delete", ParseVoiceCommand(W("删除上句")) == C::DeleteLast);
    Tr("cmd-delete2", ParseVoiceCommand(W("删除上一句。")) == C::DeleteLast);
    Tr("cmd-none-mixed", ParseVoiceCommand(W("今天天气不错，换行")) == C::None);
    Tr("cmd-none-desc", ParseVoiceCommand(W("把这段换行一下")) == C::None);
    Tr("cmd-none-empty", ParseVoiceCommand(W("   ")) == C::None);
    Tr("cmd-none-normal", ParseVoiceCommand(W("你好")) == C::None);
    Eq("cmd-name", std::wstring(xuyuan::VoiceCommandName(C::DeleteLast)), L"deletelast");
}

static void TestToolDate() {
    SYSTEMTIME now{2026, 12, 4, 31, 10, 30, 0, 0};
    std::vector<std::wstring> out;
    int consumed = 0;
    Tr("date-diff-1", xuyuan::ToolEvaluateBeforeCaret(W("2026-12-31 - 2026-01-01="), now, out, consumed));
    Tr("date-diff-val", out.size() >= 1 && out[0] == L"364 天");
    Tr("date-diff-weeks", out.size() >= 2 && out[1] == L"52 周 0 天");
    out.clear(); consumed = 0;
    Tr("date-diff-same", xuyuan::ToolEvaluateBeforeCaret(W("2026-12-31-2026-12-31="), now, out, consumed));
    Tr("date-diff-same-val", !out.empty() && out[0] == L"0 天");
    out.clear(); consumed = 0;
    Tr("date-diff-leap", xuyuan::ToolEvaluateBeforeCaret(W("2024-03-01 - 2024-02-28="), now, out, consumed));
    Tr("date-diff-leap-val", !out.empty() && out[0] == L"2 天");
    out.clear(); consumed = 0;
    Tr("date-diff-reverse", xuyuan::ToolEvaluateBeforeCaret(W("2026-01-01 - 2026-01-02="), now, out, consumed));
    Tr("date-diff-reverse-val", !out.empty() && out[0] == L"-1 天");
    {
        std::vector<std::wstring> bad;
        Tr("date-diff-bad", !xuyuan::ToolDateDiff(W("2026-02-30 - 2026-01-01"), bad));
    }
    out.clear(); consumed = 0;
    Tr("date-diff-cn", xuyuan::ToolEvaluateBeforeCaret(W("2026年1月1日 - 2025年12月31日="), now, out, consumed));
    Tr("date-diff-cn-val", !out.empty() && out[0] == L"1 天");
    // 既有功能不回归
    out.clear(); consumed = 0;
    Tr("math-still", xuyuan::ToolEvaluateBeforeCaret(W("2200+167+15="), now, out, consumed) && !out.empty() && out[0] == L"2382");
    out.clear(); consumed = 0;
    Tr("unit-still", xuyuan::ToolEvaluateBeforeCaret(W("5kg="), now, out, consumed) && !out.empty() && out[0] == L"10 斤");
}

int main() {
    TestCommands();
    TestToolDate();
    std::cout << (g_fail == 0 ? "ALL PASS: " : "SOME FAILED: ") << g_pass << " passed, " << g_fail << " failed\n";
    return g_fail == 0 ? 0 : 1;
}
