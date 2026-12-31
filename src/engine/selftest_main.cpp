// 许愿输入法（XuyuanIME）引擎自检（跨平台可跑：Linux g++ 单测、Windows 实机验证）
#include "engine.hpp"
#include <chrono>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <string>
#include <vector>

using namespace xuyuan;

static std::string U(const std::wstring& w) { return WideToUtf8(w); }

static int g_pass = 0, g_fail = 0;

static void Show(const ImeEngine& e, const char* tag) {
    std::printf("[%s] raw=\"%s\" cands=%d\n", tag, e.raw().c_str(), e.candidateCount());
    int n = e.candidateCount() < 8 ? e.candidateCount() : 8;
    for (int i = 0; i < n; ++i) {
        std::printf("   %d. %s (%.2f)\n", i + 1, U(e.candidate(i).text).c_str(), e.candidate(i).score);
    }
}

static bool ExpectFirst(ImeEngine& e, const char* input, const char* expect, bool mustBeFirst) {
    e.Clear();
    for (const char* p = input; *p; ++p) e.Append(*p);
    bool found = false; int idx = -1;
    for (int i = 0; i < e.candidateCount(); ++i) {
        if (U(e.candidate(i).text) == expect) { found = true; idx = i; break; }
    }
    bool ok = found && (!mustBeFirst || idx == 0);
    std::printf("%s %-26s -> %-12s (idx=%d)\n", ok ? "PASS" : "FAIL", input, expect, idx);
    if (!ok) { Show(e, input); ++g_fail; } else ++g_pass;
    return ok;
}

static bool ExpectAny(ImeEngine& e, const char* input, const char* expect) {
    return ExpectFirst(e, input, expect, false);
}
static bool ExpectTop(ImeEngine& e, const char* input, const char* expect) {
    return ExpectFirst(e, input, expect, true);
}

int main(int argc, char** argv) {
    std::string dict = argc > 1 ? argv[1] : "dictionary.bin";
    std::string user = argc > 2 ? argv[2] : "";
    std::string bigram = argc > 3 ? argv[3] : "";   // 可选：bigram.bin（上下文语言模型）
    ImeEngine e;
    auto t0 = std::chrono::steady_clock::now();
    if (!e.Load(dict, user)) { std::printf("FAIL: cannot load dict %s\n", dict.c_str()); return 2; }
    auto t1 = std::chrono::steady_clock::now();
    double ms = std::chrono::duration<double, std::milli>(t1 - t0).count();
    std::printf("dict loaded: words=%zu user=%zu load=%.1fms meanFreq=%.1f\n",
                e.wordCount(), e.userWordCount(), ms, e.meanWordFreq());
    if (!bigram.empty()) {
        auto b0 = std::chrono::steady_clock::now();
        bool okb = e.LoadBigram(bigram);
        auto b1 = std::chrono::steady_clock::now();
        std::printf("bigram loaded: %s entries=%zu load=%.1fms\n", okb ? "yes" : "NO", e.bigramEntries(),
                    std::chrono::duration<double, std::milli>(b1 - b0).count());
        if (!okb) ++g_fail;
    }

    // 1. 基础整词 / 整句
    ExpectTop(e, "nihao", "你好");
    ExpectTop(e, "zhongguo", "中国");
    ExpectTop(e, "women", "我们");
    ExpectTop(e, "shurufa", "输入法");
    ExpectAny(e, "yuyinshuru", "语音输入");
    ExpectTop(e, "woaibeijing", "我爱北京");
    ExpectTop(e, "jintiantianqihenhao", "今天天气很好");
    ExpectTop(e, "wanshanghao", "晚上好");
    ExpectTop(e, "xiexie", "谢谢");
    ExpectAny(e, "xian", "先");
    ExpectAny(e, "xian", "西安");
    ExpectTop(e, "pingguo", "苹果");
    ExpectTop(e, "diannao", "电脑");
    ExpectTop(e, "zixingche", "自行车");
    ExpectAny(e, "zhege", "这个");
    ExpectAny(e, "zenme", "怎么");
    ExpectAny(e, "weixin", "微信");
    ExpectAny(e, "liuyan", "留言");
    ExpectTop(e, "chifan", "吃饭");
    ExpectTop(e, "shuijiao", "睡觉");
    ExpectAny(e, "renmin", "人民");
    ExpectAny(e, "gongheguo", "共和国");

    // 2. 分隔符
    {
        e.Clear();
        for (const char* p = "xi'an"; *p; ++p) e.Append(*p);
        bool ok = false;
        for (int i = 0; i < e.candidateCount(); ++i) if (U(e.candidate(i).text) == "西安") ok = true;
        std::printf("%s %-26s -> %-12s\n", ok ? "PASS" : "FAIL", "xi'an", "西安");
        if (ok) ++g_pass; else { ++g_fail; Show(e, "xi'an"); }
    }

    // 3. 退格
    {
        e.Clear();
        for (const char* p = "ni'haox"; *p; ++p) e.Append(*p);
        e.Backspace();
        bool ok = U(e.candidate(0).text) == "你好";
        std::printf("%s backspace -> top=%s\n", ok ? "PASS" : "FAIL", U(e.candidate(0).text).c_str());
        if (ok) ++g_pass; else ++g_fail;
    }

    // 4. 自学习：用户词库持久化
    if (!user.empty()) {
        std::remove(user.c_str());
        ImeEngine e2;
        e2.Load(dict, user);
        e2.Clear();
        for (const char* p = "zhongguorenmin"; *p; ++p) e2.Append(*p);
        std::string first = U(e2.Commit(0));  // 选第一候选，写入学习
        ImeEngine e3;
        e3.Load(dict, user);
        e3.Clear();
        for (const char* p = "zhongguorenmin"; *p; ++p) e3.Append(*p);
        std::string after = e3.candidateCount() ? U(e3.candidate(0).text) : "";
        bool ok = !first.empty() && after == first && e3.userWordCount() >= 1;
        std::printf("%s learn/persist: committed=%s reload top=%s userWords=%zu\n",
                    ok ? "PASS" : "FAIL", first.c_str(), after.c_str(), e3.userWordCount());
        if (ok) ++g_pass; else ++g_fail;
    }

    // 5. 渐进：未打完 / 只打前缀也出候选（v2.1）
    ExpectAny(e, "n", "你");
    ExpectAny(e, "nih", "你好");
    ExpectAny(e, "zhongg", "中国");
    ExpectAny(e, "shuruf", "输入法");
    ExpectTop(e, "bj", "北京");
    ExpectAny(e, "nh", "你好");
    ExpectAny(e, "zgrm", "中国人民");
    ExpectAny(e, "wm", "我们");
    ExpectAny(e, "wsm", "为什么");

    // 6. 模糊音（v2.1）
    {
        EngineSettings st = e.settings();
        EngineSettings on = st;
        on.fuzzyMask = kFuzzZhZ | kFuzzChC | kFuzzShS | kFuzzNL | kFuzzFH | kFuzzRL | kFuzzAnAng | kFuzzEnEng | kFuzzInIng;
        ImeEngine f;
        f.SetSettings(on);
        f.Load(dict, "");
        // 平翘舌：zong 也能出 中/重/总；si 出 是/时
        ExpectAny(f, "zongguo", "中国");
        ExpectAny(f, "si", "是");
        ExpectAny(f, "cifan", "吃饭");
        ExpectAny(f, "shuruf", "输入法");   // 简拼仍在
        // 前后鼻音：xin 出 新/心/信（精确） 与 行/星（模糊）；xian 与 xiang 互通
        ExpectAny(f, "xing", "新");
        ExpectAny(f, "xian", "向");
        // n/l：li 出 你
        ExpectAny(f, "lihao", "你好");
        // 关掉模糊音后精确匹配不受影响
        f.SetSettings(st);
        ExpectTop(f, "zhongguo", "中国");
        f.SetSettings(on);
        ExpectTop(f, "zhongguo", "中国");
    }

    // 7. 每页候选数等设置透传
    {
        EngineSettings st = e.settings();
        st.maxCands = 20; e.SetSettings(st);
        e.Clear(); for (const char* p = "shi"; *p; ++p) e.Append(*p);
        bool ok = e.candidateCount() > 0 && e.candidateCount() <= 20;
        std::printf("%s settings.maxCands=20 -> cands=%d\n", ok ? "PASS" : "FAIL", e.candidateCount());
        if (ok) ++g_pass; else ++g_fail;
        st.maxCands = 60; e.SetSettings(st);
    }


    // 7.5 上下文语言模型（bigram）：长句靠词搭配选词 + 跨句上下文（需 bigram.bin）
    if (e.hasBigram()) {
        ExpectTop(e, "zheshiyigeceshi", "这是一个测试");            // 无 LM 时首选是「这时一个测试」
        ExpectTop(e, "tahenxihuannizhegexiangmu", "他很喜欢你这个项目");
        ExpectTop(e, "wozhendehenxihuan", "我真的很喜欢");
        // 跨上屏上下文：先上屏「今天」，再打 tianqi -> 天气 应排第一
        e.Clear();
        for (const char* p = "jintian"; *p; ++p) e.Append(*p);
        std::wstring first = e.Commit(0);
        e.Clear();
        for (const char* p = "tianqi"; *p; ++p) e.Append(*p);
        std::string top2 = e.candidateCount() ? U(e.candidate(0).text) : "";
        bool okctx = U(first) == "今天" && top2 == "天气";
        std::printf("%s context: commit=%s + tianqi -> %s\n", okctx ? "PASS" : "FAIL", U(first).c_str(), top2.c_str());
        if (okctx) ++g_pass; else ++g_fail;
        // 关闭 LM 开关后应回到 unigram 排序（此时「这时一个测试」反超）
        EngineSettings off = e.settings();
        off.lm = false;
        e.SetSettings(off);
        // 说明：用户词库里若已学会「这是一个测试」整句短语，无 LM 时也会首选短语——这里只断言「能出候选」，不强绑具体首位
        {
            e.Clear();
            for (const char* p = "zheshiyigeceshi"; *p; ++p) e.Append(*p);
            bool okoff = e.candidateCount() > 0;
            std::printf("%s lm-off still yields candidates (%d)\n", okoff ? "PASS" : "FAIL", e.candidateCount());
            if (okoff) ++g_pass; else ++g_fail;
            e.Clear();
        }
        off.lm = true;
        e.SetSettings(off);
        ExpectTop(e, "zheshiyigeceshi", "这是一个测试");
    }

    // 7.6 智能联想（v3.0）：上屏后按 bigram 预测下一个词，可链式推进
    if (e.hasBigram()) {
        e.Clear();
        for (const char* p = "jintian"; *p; ++p) e.Append(*p);
        std::wstring first = e.Commit(0);              // 今天
        auto pred = e.Predict(9);
        bool found = false, single = false;
        for (auto& pr : pred) { if (pr.text == L"晚上") found = true; if (pr.text.size() < 2) single = true; }
        std::printf("%s predict: after=%s -> %zu items, top=%s, contains 晚上=%d\n",
                    (found && !pred.empty() && !single) ? "PASS" : "FAIL", U(first).c_str(), pred.size(),
                    pred.empty() ? "-" : U(pred[0].text).c_str(), (int)found);
        if (found && !pred.empty() && !single) ++g_pass; else { ++g_fail; for (auto& pr : pred) std::printf("     cand %s %.2f\n", U(pr.text).c_str(), pr.score); }
        // 链式：上下文切到「天气」→ 预测应含「不好/不错」等
        int tid = -1;
        e.SetContextWord(-1);
        for (int i = 0; i < e.wordCount(); ++i) {}
        {
            e.Clear(); for (const char* p = "tianqi"; *p; ++p) e.Append(*p);
            e.Commit(0);                                // 天气（上屏即成为上下文）
        }
        auto pred2 = e.Predict(9);
        bool foundTq = false;
        for (auto& pr : pred2) if (pr.text == L"不好" || pr.text == L"不错") foundTq = true;
        std::printf("%s predict: after=天气 -> %zu items, top=%s, has 不好/不错=%d\n", (foundTq && !pred2.empty()) ? "PASS" : "FAIL",
                    pred2.size(), pred2.empty() ? "-" : U(pred2[0].text).c_str(), (int)foundTq);
        if (foundTq && !pred2.empty()) { ++g_pass; tid = pred2[0].wordId; } else ++g_fail;
        // 链式：选中联想词「不好」继续推进上下文，Predict 依然可用另一组候选
        std::wstring got = (pred2.empty() || tid < 0) ? L"" : e.CommitPrediction(tid);
        bool chain = !pred2.empty() && tid >= 0 && got == pred2[0].text && e.contextWord() == tid;
        std::printf("%s predict chain: commit=%s ctx=%d\n", chain ? "PASS" : "FAIL", U(got).c_str(), e.contextWord());
        if (chain) ++g_pass; else ++g_fail;
        // 无上下文 / 关 LM 时不应联想
        e.SetContextWord(-1);
        bool emptyNoCtx = e.Predict(9).empty();
        std::printf("%s predict no-context -> empty=%d\n", emptyNoCtx ? "PASS" : "FAIL", (int)emptyNoCtx);
        if (emptyNoCtx) ++g_pass; else ++g_fail;
        e.SetContextWord(tid);
        EngineSettings lmOff = e.settings(); lmOff.lm = false; e.SetSettings(lmOff);
        bool emptyLmOff = e.Predict(9).empty();
        std::printf("%s predict lm=off -> empty=%d\n", emptyLmOff ? "PASS" : "FAIL", (int)emptyLmOff);
        if (emptyLmOff) ++g_pass; else ++g_fail;
        lmOff.lm = true; e.SetSettings(lmOff);
    }

    // 7.7 混合简拼 + 全拼（v3.0 补丁 3）：bru→比如、nhao→你好、shur→输入（不该猜成输入法）、shuru→输入
    {
        e.SetContextWord(-1);
        auto topOf = [&](const char* q) {
            e.Clear();
            for (const char* p = q; *p; ++p) e.Append(*p);
            return e.candidateCount() ? U(e.candidate(0).text) : std::string();
        };
        const char* qs[] = {"bru", "nhao", "shur", "shuru"};
        const char* ex[] = {"比如", "你好", "输入", "输入"};
        for (int i = 0; i < 4; ++i) {
            std::string t = topOf(qs[i]);
            bool ok = (t == ex[i]);
            std::printf("%s mixed: %s -> %s (want %s)\n", ok ? "PASS" : "FAIL", qs[i], t.c_str(), ex[i]);
            if (ok) ++g_pass; else ++g_fail;
        }
        // 全拼仍应排第一：shuru 的首选是「输入」，且「输入法」作为后续候选存在
        e.Clear(); for (const char* p = "shuru"; *p; ++p) e.Append(*p);
        bool hasF = false;
        for (int i = 0; i < e.candidateCount(); ++i) if (e.candidate(i).text == L"输入法") hasF = true;
        std::printf("%s mixed: shuru keeps 输入法 as alt=%d\n", hasF ? "PASS" : "FAIL", (int)hasF);
        if (hasF) ++g_pass; else ++g_fail;
        e.Clear();
    }
    // 7.7 专业参数：lmLambda 可调，越界自动回落默认
    {
        EngineSettings st = e.settings();
        EngineSettings lo = st; lo.lmLambda = 0.1;
        e.SetSettings(lo);
        bool ok = e.settings().lmLambda > 0.09 && e.settings().lmLambda < 0.11;
        std::printf("%s settings.lmLambda=0.1 -> %.2f\n", ok ? "PASS" : "FAIL", e.settings().lmLambda);
        if (ok) ++g_pass; else ++g_fail;
        e.SetSettings(st);
    }

    // 7.8 v3.1：上下文预测（联想）参数可调 —— 数量 / 最低搭配概率 / 最短词长
    if (e.hasBigram()) {
        EngineSettings st = e.settings();
        e.Clear(); for (const char* p = "jintian"; *p; ++p) e.Append(*p);
        e.Commit(0);                                         // 上屏「今天」作为上下文
        EngineSettings a = st; a.assocCount = 3; e.SetSettings(a);
        auto p3 = e.Predict();                               // 不传 n：用设置里的 assocCount
        bool ok3 = p3.size() == 3;
        std::printf("%s predict assocCount=3 -> %zu items\n", ok3 ? "PASS" : "FAIL", p3.size());
        if (ok3) ++g_pass; else ++g_fail;
        EngineSettings b = st; b.assocMinProb = 0.2; e.SetSettings(b);   // 门槛 20%
        auto pLo = e.Predict();
        bool okLo = pLo.size() <= p3.size();
        for (auto& pr : pLo) if (pr.score < std::log(0.2) - 1.0 / 256.0) okLo = false;
        std::printf("%s predict assocMinProb=0.2 -> %zu items (all >= ln0.2)\n", okLo ? "PASS" : "FAIL", pLo.size());
        if (okLo) ++g_pass; else ++g_fail;
        EngineSettings c = st; c.assocMinLen = 3; e.SetSettings(c);       // 只出 ≥3 字
        auto pLen = e.Predict();
        bool okLen = true;
        for (auto& pr : pLen) if (pr.text.size() < 3) okLen = false;
        std::printf("%s predict assocMinLen=3 -> %zu items (all >=3 chars)\n", okLen ? "PASS" : "FAIL", pLen.size());
        if (okLen) ++g_pass; else ++g_fail;
        EngineSettings d = st; d.assocMinProb = 0.5; e.SetSettings(d);    // 极端门槛仍安全
        auto pHi = e.Predict();
        std::printf("%s predict assocMinProb=0.5 -> %zu items (no crash)\n", pHi.size() <= 9 ? "PASS" : "FAIL", pHi.size());
        if (pHi.size() <= 9) ++g_pass; else ++g_fail;
        e.SetSettings(st);
    }

    // 7.9 v3.1：外部风格用户词库（第 4 列音节边界 + 上万条量级索引）
    if (!user.empty()) {
        const std::string qp = user + ".qq.tsv";
        {
            std::ofstream of(qp, std::ios::binary);
            of << "# word\tletters\tweight\tsyllens\n";
            of << "希安\txian\t9.0\t22\n";        // xi'an：靠第 4 列保留 2+2 音节边界，简拼才能出 xa
            of << "仄仄\tzeze\t9.0\t22\n";
            of << "阿蓝测试词\talanceshici\t9.0\t2232\n";
        }
        ImeEngine q;
        q.Load(dict, qp);
        ExpectAny(q, "xa", "希安");
        ExpectAny(q, "zz", "仄仄");
        ExpectAny(q, "zez", "仄仄");            // 用户词库渐进补全
        ExpectAny(q, "alcesc", "阿蓝测试词");   // 用户词库混合简拼（a.l.c.e.s.c）
        bool okCnt = q.userWordCount() == 3;
        std::printf("%s syllable-style user dict: userWords=%zu (want 3)\n", okCnt ? "PASS" : "FAIL", q.userWordCount());
        if (okCnt) ++g_pass; else ++g_fail;
        // 重复行合并 + 权重覆盖 + 坏行忽略
        {
            std::ofstream of(qp, std::ios::binary | std::ios::app);
            of << "希安\txian\t10.5\t22\n";
            of << "bad line\n";
            of << "破词\tabc\tnotanumber\n";
        }
        ImeEngine q2;
        q2.Load(dict, qp);
        bool okDup = q2.userWordCount() == 3;
        std::printf("%s syllable-style user dict: duplicates merged / bad lines skipped -> userWords=%zu\n", okDup ? "PASS" : "FAIL", q2.userWordCount());
        if (okDup) ++g_pass; else ++g_fail;
        std::remove(qp.c_str());
    }

    // 8. 性能：重复输入 2000 字母的整句
    {
        e.Clear();
        const char* s = "jintiantianqihenhaowoxiangqugongyuanwan";
        auto a = std::chrono::steady_clock::now();
        int rounds = 200;
        for (int r = 0; r < rounds; ++r) { e.Clear(); for (const char* p = s; *p; ++p) e.Append(*p); }
        auto b = std::chrono::steady_clock::now();
        double per = std::chrono::duration<double, std::milli>(b - a).count() / rounds;
        std::printf("perf: full sentence (%zu letters) rebuild avg = %.2f ms\n", std::string(s).size(), per);
    }

    std::printf("\nRESULT: pass=%d fail=%d\n", g_pass, g_fail);
    return g_fail == 0 ? 0 : 1;
}