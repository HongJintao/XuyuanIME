# v3.2.0 进度管理 · 「会断句」

> 更新：2026-12-31 · 环境：云主机 vm（Linux，交叉编译 Windows x64）
> 目的：上下文被压缩时，靠本文件 + `WORKLOG-v3.2.md` 恢复全部状态。

## 本轮目标（用户 2026-12-31 指令）

1. 只做 P0，但**去掉「长按录音时切换窗口/输入框不打断」**（用户批注：太麻烦、容易出 bug）。
2. P1、P2 全部落到待做文档：`docs/TODO-P1-P2.md`。
3. 做好进度/日志管理文件（本文件 + `WORKLOG-v3.2.md`）。
4. 做完查 bug，然后推到 GitHub 仓库更新。

## 范围

| 编号 | 项目 | 状态 |
|---|---|---|
| P0-1 | 语音标点判定引擎（完整/仅句末/空格/关闭 四档，多标点，中英保护） | [ ] |
| P0-2 | 按住说话、松手结束（默认右 Alt，可配置/可关闭） | [ ] |
| P0-3 | 人机共驾：识别前热词偏置 + 纠错学习回流（`Ctrl+Alt+L` 记住改词） | [ ] |
| D1 | 进度/工作日志 + P1/P2 待办文档 | [x] |
| D2 | 设置页、默认配置、README、CHANGELOG、版本号升 v3.2.0 | [ ] |
| D3 | 单测 + 交叉编译 + 引擎自检 + 缺陷检查 | [ ] |
| D4 | 打包 `XuyuanIME-v3.2.0.zip` | [ ] |
| D5 | 推送 GitHub main（补齐 v3.1.0 + v3.2.0）并发布 Release | [ ] |

## 已核实事实 / 决策

- 本地工作区：`/home/user/Doubao/chats/38413266445142053/v2`（**不是 git 仓库**）；GitHub `HongJintao/XuyuanIME` 的 main 目前只到 **v3.0.0**（v3.1.0 只在本机 stage，未推上去）。
- `gh` 未登录；GitHub 更新走 GitHub 连接器（文件读写/提交）+ 临时 Actions workflow（下载本地上传的同步包并提交；大 zip 走 Release 上传后删除 workflow）——沿用 `github-release-binary-hosting` 经验。
- sherpa-onnx v2.0.4 C API 支持 `SherpaOnnxOnlineRecognizerConfig.hotwords_file/hotwords_buf/hotwords_score`；热词需要 `modified_beam_search` 才生效；默认中文模型 tokens 为 2002 个（部分生僻字如「洪」「涛」不在词表，不可偏置，只能事后替换/学习记录）。
- 用户偏好：纯本地离线、默认不依赖账号/云；配置全部走 ini；尽量不引入额外运行时依赖。

## 关键接口（实现后回填）

- `src/voiceime/punct_engine.h`：
- `src/voiceime/learn_core.h`：
- `src/voiceime/xuyuan.cpp` 新增配置项：
- 测试命令：

## 验证证据（回填）

- 单测：
- 交叉编译：
- 引擎自检：
- 包校验：

## 阻塞 / 待真机确认

- Linux 环境无法运行 Windows GUI/音频，右 Alt 钩子、剪贴板选区复制、托盘交互需在天池 Windows 真机复测（用户已卸载旧版，未擅自安装）。
