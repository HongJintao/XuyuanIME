# 许愿输入法 v3.3.0 工作日志

## 2026-12-31

1. 排除范围：本轮只做 P1（P1-1 流式上屏、P1-2 口语整理、P1-3 联想栏小工具），P2 保留在 `docs/TODO-P1-P2.md`。跨窗口不打断录音保持砍掉。
2. 新增纯逻辑头文件与单测：
   - `src/voiceime/stream_core.h`：`StartsWith` / `LongestCommonPrefix` / `StableCommitTarget` / `CountBackspaces` / `PlanFinalReconcile`。
   - `src/voiceime/cleanup_core.h`：`CleanupSpokenText`（改口截断、卡壳合并、句首口头语、标点整理）。
   - `src/ime/tool_candidates.h`：`ToolEvalMath`、`ToolConvertUnit`、`ToolEvaluateBeforeCaret`、`ToolCandidatesForPinyin`（跨平台 SYSTEMTIME 兜底）。
   - `tests/test_voice_p1.cpp`：57 条断言全过（`g++ -O2 -std=c++17 -Wall -Wextra -I src/voiceime -I src/ime tests/test_voice_p1.cpp -o /tmp/test_voice_p1 && /tmp/test_voice_p1`）。
3. 语音条接入（`src/voiceime/xuyuan.cpp`）：
   - 新增 `live_commit`（默认 1）、`spoken_cleanup`（默认 0）读写与默认配置写入。
   - `BuildFinalText` 统一管线：去空白 → 热词替换 →（可选）口语整理 → 标点引擎 → 尾空格。
   - 点按模式流式：`HandleAudio` 用稳定前缀增量 `SendUnicodeText`，只提交跨两帧一致且保留最后一字/不切断英文与代理对的前缀。
   - 收尾 `EmitPointFinal`：`PlanFinalReconcile` 计算需退格数并补发后缀；最终为空时退掉已发前缀；`CMD_POINT_START/STOP` 与连续模式切换时清零流式状态。
   - 修 bug：`EmitPointFinal` 中剪贴板模式不重复退格；流式期间不上标点，标点只在终稿补。
4. 文本服务接入（`src/ime/text_service.{h,cpp}`）：
   - 新增成员 `toolsEnabled_` / `pinyinTools_` / `toolExprActive_` / `exprTools_` / `exprReplaceChars_`。
   - 组合候选合并：`TotalCandidates` / `CombinedCandidate` / `CommitCombinedIndex`；`ShowCandidates` 每次按当前拼音重算 `rq/sj/xq` 与 emoji/标点候选；选择、翻页、空格、标点提交、触屏路径统一走合并索引。
   - 非组合态 `=`：不吞键（放行宿主输出），用 `kOpToolEval` 同步编辑会话读光标前 96 个 UTF-16 单元并补上 `=` 求值（修正：TSF OnKeyDown 早于宿主插入按键），显示候选窗；`1-9/空格/点击` 走 `kOpToolReplace` 替换；`Esc/退格/其他键` 清理状态；候选窗外部点击关闭回调同步清理。
   - 修 bug：`ToolEvaluateBeforeCaret` 调用参数（`vector` + `int consumed`）与 `consumed.size()` 笔误已修正。
5. 设置界面（`src/tools/settings_gui.cpp`）：版本号 3.3.0；输入页新增「联想栏小工具」；语音页新增「流式上屏」「口语整理」；加载/保存三个 ini 开关；关于页内置更新记录加 v3.3.0 并移除第三方品牌名。
6. 默认配置：`package/config.default.ini` 新增 `live_commit=1`、`spoken_cleanup=0`、`tools=1`。
7. 品牌合规清理：CHANGELOG、README、README-v2、THIRD_PARTY_NOTICES、release-notes-v3、TODO-P1-P2、settings_gui、engine.cpp、selftest_main.cpp、text_service 注释与测试数据中的第三方输入法名称全部改为泛化表述。
8. 复查修 bug：`stream_core.h` 收尾对账公共前缀不再切在 UTF-16 代理对中间（补 2 条断言）；小工具候选改为置顶，`rq/sj/xq` 与 `wei xiao` 等 emoji 候选第一页即可选；`tests/test_voice_core.cpp` 测试数据品牌词替换后同步预期（48/48）。
9. 验证：P1 单测 57/57、核心单测 48/48、引擎自检 pass=71 fail=0、`bash src/voiceime/build.sh` 与 `bash scripts/build_ime.sh` 均通过（DLL 1,709,568 B / Settings 896,000 B / Setup 740,352 B / Selftest 1,586,176 B）；待打包发布 v3.3.0。
10. 打包发布：组装 `stage/XuyuanIME-v3.3.0`（207 MB，zip 147,307,905 B），制作同步包并推送 GitHub main；Release v3.3.0 发布成功，附件 SHA256 校验一致；临时同步 workflow 已自动删除（commit `3c04b9de`）。首次 workflow 在从临时 CDN 下载大附件时 TLS 失败（exit 35），改为 `--http1.1` + 多次重试后成功；同步补齐 README.en / CONTRIBUTING / ROADMAP / FAQ / BUILD / ARCHITECTURE / 安装说明，并清理所有第三方输入法品牌提及。
