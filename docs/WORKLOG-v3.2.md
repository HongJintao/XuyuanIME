# v3.2.0 工作日志

> 只追加不覆盖；每条记录时间、动作、结果/证据，方便上下文压缩后恢复。

## 2026-12-31

- 10:20 接到本轮任务：做 P0（去掉跨窗口不打断项）、P1/P2 落待办文档、写进度/日志、查 bug 并推 GitHub。
- 10:21 核对 GitHub 仓库 `HongJintao/XuyuanIME`：main 仅到 v3.0.0（CHANGELOG 5144 字节、README 16375 字节），本地已有 v3.1.0；确认本轮需一并补齐 v3.1.0 + v3.2.0。
- 10:22 核对 sherpa-onnx 头文件：`hotwords_buf` / `hotwords_score` 存在；在线热词要求 `modified_beam_search`；默认中文模型词表 2002 行（含 315 个 `▁` token），部分生僻字缺失。
- 10:23 建立 `docs/PROGRESS-v3.2.md`、`docs/WORKLOG-v3.2.md`、`docs/TODO-P1-P2.md`；创建任务 #26-#31。
- 10:25 完成 `punct_engine.h` / `learn_core.h` / `xuyuan.cpp` Part A-C：四档标点、按住说话钩子（含取消补发按键）、热词偏置、剪贴板改词学习、托盘/热键/配置读取；设置界面新增 5 个控件并升版 v3.2.0。
- 10:28 修复 `g_hotwordsBufUtf8` 类型（wstring→string）与学习词库路径反斜杠转义；语音条首次交叉编译通过。
- 10:31 给 `g_lastEmitted` 加 `g_uiMu` 锁；复跑单测 48/48、引擎自检 71/71；`bash scripts/build_ime.sh` 全量编译通过。
- 10:32 更新 `package/config.default.ini`、`CHANGELOG.md`、`README.md`、`release-notes-v3.2.md`；组装 `stage/XuyuanIME-v3.2.0` 并打包 zip（141M，SHA256 adc4a50…f44bf）；上传同步包与 zip 到 CDN（仅用于临时 workflow）。
- 10:33 通过 GitHub 连接器提交临时 workflow；push 触发后自动同步源码/文档并创建 Release v3.2.0 上传 `XuyuanIME-v3.2.0.zip`，随后自动删除 workflow。
- 10:35 验证 Release 附件可下载（HTTP 200，147,256,867 B），`.github/workflows/sync-v3.2.0.yml` 已删除；回填进度/日志/待办文档并提交。
