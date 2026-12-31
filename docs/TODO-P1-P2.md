# 待办清单 · P1 / P2（v3.2 后落地）

> P0 已进入 v3.2.0（见 `CHANGELOG.md` / `docs/PROGRESS-v3.2.md`）；P1 已进入 v3.3.0（见 `docs/PROGRESS-v3.3.md`）；P2 已进入 v3.4.0（见 `docs/PROGRESS-v3.4.md`）。
> 本文件只记「还没做、以后要做」的事，以及已砍掉的项，避免上下文被压缩后丢失。

## 用户明确砍掉、不再排期的项

- ~~长按录音时切换窗口/输入框不打断录音~~：用户 2026-12-31 明确回复「这个可以不用，太麻烦了，而且容易出 bug」。除非用户以后主动提出，不再实现，也不作为 P0/P1/P2 交付项。

## P1（✅ 已完成，v3.3.0）

- [x] **P1-1 流式上屏**：点按模式跨两帧稳定前缀增量上屏，收尾与最终文本对账；前缀不一致时退格修正，最终为空时回退清掉；开关 `live_commit`（默认开），剪贴板模式/连续模式不启用。
- [x] **P1-2 口语整理**：本地规则清理口头语（嗯/啊/呃/额/唔、句首「那个/就是」）、合并 3 次以上卡壳重复（保留「看看/说说/哈哈哈」）、识别「不对，改成… / 应该是… / 我是说… / 纠正一下…」取最后一次改口；默认关闭（`spoken_cleanup`），保留原文可还原。
- [x] **P1-3 联想栏小工具**：行内四则运算/括号/百分号/除零保护（`2200+167+15=`）；单位换算（长度/重量/温度/数据/时间）；`date=` / `time=` / `now=` / `week=` 与中文关键字；拼音候选 `rq/sj/xq` + emoji/常用标点精确映射（`weixiao`→😊 等）；开关 `tools`（默认开）。
- 实现位置：`src/voiceime/stream_core.h`、`src/voiceime/cleanup_core.h`、`src/ime/tool_candidates.h`，单测 `tests/test_voice_p1.cpp`。

## P2（✅ 已完成，v3.4.0）

### P2-1 语音指令
- [x] 整句终稿识别「换行 / 新段落 / 删除上句 / 发送」并直接执行动作：`src/voiceime/voice_commands.h` 纯逻辑 + `xuyuan.cpp` `TryExecuteVoiceCommand`；只在整句是指令时触发，流式已上屏先退格再执行；`voice_commands` 开关默认开，单测 `tests/test_voice_p2.cpp`。

### P2-2 麦克风独占 / 降噪
- [x] 新增 WASAPI 采集后端 `src/voiceime/wasapi_capture.h`：默认共享模式（AUTOCONVERTPCM 16k 单声道），`wasapi_exclusive=1` 可试独占；设备不支持/失败自动回退共享，再失败回退原 waveIn 路径；`audio_backend=auto|wasapi|wavein`，`xuyuan.log` 记录实际后端。

### P2-3 个人词库 / 常用语跨设备
- [x] 继续离线 zip + 同步盘方案；zip 导出新增 `learned_hotwords.txt`，导入 zip 时自动合并去重。

### P2-4 保留并强化 DIY 优势
- [x] 主题/热词/标点/纠错/流式/口语/上屏方式/尾空格/语音指令全部走纯文本 ini；`LoadBehaviorFromIni` 扩展热重载 `paste_mode` / `append_space` / `voice_commands`（其余原有热重载项保持）。
- [ ] 仍需重启语音条才生效：热键、模型目录与四个模型文件、`hotwords_bias`/`hotwords_score`、`input_device`、`audio_backend`、`wasapi_exclusive`、`endpoint_silence`（模型与设备重建成本高，暂不做热切换）。

### P2-5 小工具继续扩展
- [x] 日期差：`2026-12-31 - 2026-01-01=` → `364 天` / `52 周 0 天`（支持 `-` `/` `.` 与中文年月日、闰年校验）。
- [x] 多单位一步换算保持（`5kg=` → 10 斤 / lb / g 等）。
- [ ] 汇率换算（需联网，与纯离线定位冲突，暂不做）与剪贴板历史（待按需再加）。

## 明确不做 / 反面清单

- 默认热键与游戏冲突且不能改（许愿已做成 `hold_hotkey` 可改/可关）。
- 中英混输自动加空格且无开关。
- 验证码输入时联想反复弹出、没有「暂不联想」。
- 为了「智能」过度改写原意，把用户改口、强调语气全删掉（口语整理默认关闭，可还原）。
- 强制登录账号 / 云端依赖。

## 发布与运营待办

- 实机验证（Windows）：v3.3.0 的流式上屏、口语整理、行内计算/单位换算/日期/emoji 候选，以及 v3.4.0 的 WASAPI 采集、语音指令按键注入、词库 zip 学习词库导入导出需在真机 Windows 上复测（Linux 交叉编译环境只能跑纯逻辑单测）。
- docs/ROADMAP.md / FAQ / BUILD / ARCHITECTURE 已补 v3.4 口径。
- v3.4.0 发布后待办：Windows 实机听测 WASAPI 共享/独占与 waveIn 回退日志；v3 设置中心界面截图补拍。
