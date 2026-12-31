# 许愿输入法 v3.4.0 进度管理

> 版本主题：「会听话 · 稳采集 · 更顺手」；目标：落地 `docs/TODO-P1-P2.md` 中的 P2-1～P2-5（可离线落地部分），并发布 v3.4.0。

## 状态总览

| 项 | 内容 | 状态 |
|---|---|---|
| P2-1 语音指令 | `src/voiceime/voice_commands.h` + `xuyuan.cpp` 终稿指令执行（换行/新段落/删除上句/发送） | ✅ 已完成，默认开，可配置关闭 |
| P2-2 WASAPI 采集 | `src/voiceime/wasapi_capture.h`（共享 + 可选独占，AUTOCONVERTPCM 16k）；失败自动回退 waveIn | ✅ 已完成，待 Windows 实机听测 |
| P2-3 词库导出 | 设置中心 zip 导出新增 `learned_hotwords.txt`；导入 zip 自动合并去重 | ✅ 已完成 |
| P2-4 热重载/DIY | `LoadBehaviorFromIni` 扩展热重载 `paste_mode` / `append_space` / `voice_commands`（标点/纠错/流式/口语/外观原已热重载） | ✅ 已完成（热键/模型/采集设备/断句需重启，见边界） |
| P2-5 小工具扩展 | 日期差 `2026-12-31 - 2026-01-01=` → `364 天` / `52 周 0 天`（支持 `-` `/` `.` 与中文年月日） | ✅ 已完成 |
| 纯逻辑单测 | `tests/test_voice_p2.cpp`（29 条断言：语音指令 + 日期差/既有工具回归） | ✅ 29/29 通过 |
| 回归单测 | `tests/test_voice_p1.cpp` 57/57、`tests/test_voice_core.cpp` 48/48、引擎自检 pass=71 fail=0 | ✅ 通过 |
| 设置界面 | 版本 3.4.0；语音页新增「语音指令」开关；词库页导出说明更新；内置更新记录加 v3.4.0 | ✅ 已完成 |
| 默认配置 | `package/config.default.ini` 新增 `voice_commands` / `audio_backend` / `wasapi_exclusive` | ✅ 已完成 |
| 文档 | CHANGELOG / release-notes-v3.4 / README / README.en / ROADMAP / FAQ / BUILD / ARCHITECTURE / 安装说明 / TODO / 本文件 / WORKLOG | ✅ 已完成 |
| 交叉编译 | `bash scripts/build_ime.sh`（DLL 1,713,664 B / Settings 902,656 B / Setup 740,352 B / Selftest 1,586,176 B）与 `bash src/voiceime/build.sh`（XuyuanIME.exe 956,928 B） | ✅ 通过 |
| 品牌清理 | 发布前 grep 确认仓库与发布包无其它输入法品牌名 | ✅ 已完成 |
| 打包推送 | stage `XuyuanIME-v3.4.0` + GitHub main + Release v3.4.0（`XuyuanIME-v3.4.0.zip` 147,356,444 B · SHA256 `c1d987095173051eb7080fbcddb517ab7131ad1b9ae8fac1bc6a140d0e93a3e6`） | ✅ 已发布：<https://github.com/HongJintao/XuyuanIME/releases/tag/v3.4.0> |

## 已知边界 / 待实机验证

- Linux 环境只能跑纯逻辑单测、交叉编译和静态检查；WASAPI 采集、语音指令按键注入、学习词库导出/导入需在 Windows 真机复测。
- WASAPI 共享模式在旧系统（不支持事件驱动共享流）会自动回退 waveIn；独占模式设备不支持 16k 时也会自动回退共享/独占失败后回退 waveIn，`xuyuan.log` 会记录 `recorder: WASAPI ...` / `fallback waveIn`。
- 语音指令只在整句终稿触发（整句只包含指令词，忽略首尾空白与末尾标点），避免「今天天气不错，换行」类误触发；可在设置 → 语音关闭。
- 仍需重启语音条才生效的配置：热键、模型目录与四个模型文件、`hotwords_bias`/`hotwords_score`、`input_device`、`audio_backend`、`wasapi_exclusive`、`endpoint_silence`。
- 汇率换算（需联网）与剪贴板历史未实现，保留为后续按需项。

## 关联文件

- 工作日志：`docs/WORKLOG-v3.4.md`
- 待办文档：`docs/TODO-P1-P2.md`
- 发布说明：`release-notes-v3.4.md`
