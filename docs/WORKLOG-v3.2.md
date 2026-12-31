# v3.2.0 工作日志

> 只追加不覆盖；每条记录时间、动作、结果/证据，方便上下文压缩后恢复。

## 2026-12-31

- 10:20 接到本轮任务：做 P0（去掉跨窗口不打断项）、P1/P2 落待办文档、写进度/日志、查 bug 并推 GitHub。
- 10:21 核对 GitHub 仓库 `HongJintao/XuyuanIME`：main 仅到 v3.0.0（CHANGELOG 5144 字节、README 16375 字节），本地已有 v3.1.0；确认本轮需一并补齐 v3.1.0 + v3.2.0。
- 10:22 核对 sherpa-onnx 头文件：`hotwords_buf` / `hotwords_score` 存在；在线热词要求 `modified_beam_search`；默认中文模型词表 2002 行（含 315 个 `▁` token），部分生僻字缺失。
- 10:23 建立 `docs/PROGRESS-v3.2.md`、`docs/WORKLOG-v3.2.md`、`docs/TODO-P1-P2.md`；创建任务 #26-#31。
