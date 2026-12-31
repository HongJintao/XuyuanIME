# 许愿输入法 v3.3.0 进度管理

> 版本主题：「会边说边出 · 会整理口语 · 会算数」；目标：落地 P1-1 / P1-2 / P1-3，并清理仓库中所有第三方输入法品牌提及。

## 状态总览

| 项 | 内容 | 状态 |
|---|---|---|
| 纯逻辑层 | `src/voiceime/stream_core.h`（稳定前缀 + 收尾对账） | ✅ 已完成，单测覆盖 |
| 纯逻辑层 | `src/voiceime/cleanup_core.h`（口语整理规则） | ✅ 已完成，单测覆盖 |
| 纯逻辑层 | `src/ime/tool_candidates.h`（数学/单位/日期/emoji 标点） | ✅ 已完成，单测覆盖 |
| 单元测试 | `tests/test_voice_p1.cpp`（57 条断言） | ✅ 57/57 通过 |
| P1-1 接入 | `src/voiceime/xuyuan.cpp` 点按模式流式上屏 + 收尾对账 | ✅ 已接入，交叉编译通过 |
| P1-2 接入 | `xuyuan.cpp` BuildFinalText 管线 + `spoken_cleanup` 配置 | ✅ 已接入，默认关闭 |
| P1-3 接入 | `src/ime/text_service.{h,cpp}` 合并候选 / 行内表达式替换 | ✅ 已接入，交叉编译通过 |
| 设置界面 | `src/tools/settings_gui.cpp` 新增三个开关 + 版本号 3.3.0 + 更新记录 | ✅ 已完成 |
| 默认配置 | `package/config.default.ini` 新增 `live_commit` / `spoken_cleanup` / `tools` | ✅ 已完成 |
| 文档 | CHANGELOG / release-notes-v3.3 / README / TODO-P1-P2 / 本文件 / WORKLOG | ✅ 已完成 |
| 品牌清理 | 仓库内所有第三方输入法名称/类比改为泛化表述 | ✅ 已完成（发布前已 grep 复核） |
| 交叉编译 | `bash scripts/build_ime.sh`（DLL/设置/注册器/自检） | ✅ 通过 |
| 引擎自检 | `src/engine/selftest_main.cpp` | ✅ 通过（pass=71 fail=0） |
| 打包推送 | stage `XuyuanIME-v3.3.0` + GitHub main + Release v3.3.0 | ✅ 已完成 |
| Release 附件 | `XuyuanIME-v3.3.0.zip` 147,307,905 B · SHA256 `d2240d298baeb4877d4c0b38bd6e132556213c5dab8b6a5f5daae1dad9a5853e` | ✅ 已发布：<https://github.com/HongJintao/XuyuanIME/releases/tag/v3.3.0> |

## 已知边界 / 待实机验证

- Linux 环境只能做纯逻辑单测、交叉编译和静态检查；Windows 真机的 TSF 宿主交互（流式上屏对账、退格跨行、`=` 读取光标前文本）需实机复测。
- `=` 行内求值依赖 TSF 同步编辑会话读取光标前最多 96 个 UTF-16 单元；极端宿主若不支持同步编辑会话则自动不弹候选，不影响正常输入。
- 口语整理默认关闭，避免写稿/口述场景误删原意。

## 关联文件

- 工作日志：`docs/WORKLOG-v3.3.md`
- 待办（P2）：`docs/TODO-P1-P2.md`
- 发布说明：`release-notes-v3.3.md`
