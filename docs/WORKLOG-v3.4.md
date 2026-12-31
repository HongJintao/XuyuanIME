# 许愿输入法 v3.4.0 工作日志

## 2026-12-31

1. 范围：按 `docs/TODO-P1-P2.md` 落地 P2-1～P2-5（离线可落地部分），不碰用户已砍掉的「跨窗口不打断录音」。
2. P2-1 语音指令：
   - 新增纯逻辑 `src/voiceime/voice_commands.h`：`ParseVoiceCommand`（仅整句匹配，去首尾空白与末尾标点；支持 换行/回车/另起一行/下一行、新段落/另起一段/新的一段/新起一段、删除上句/删掉上句/删除上一句/删掉上一句、发送/发出/发送出去）。
   - `src/voiceime/xuyuan.cpp` 新增 `TryExecuteVoiceCommand`：终稿命中时先退掉已流式上屏的 `g_liveCommitted`，再执行动作——换行/发送发 Enter、新段落发两次 Enter、删除上句按 `g_lastEmitted` 退格并清空记忆；`EmitPointFinal`（clearLive=true）与 `EmitText` 均先判定。新增 `voice_commands` 配置（默认 1，设置 → 语音可关，保存热重载）。
   - 单测 `tests/test_voice_p2.cpp` 覆盖 13 条指令断言（含混合句不误触发）。
3. P2-2 WASAPI 采集：
   - 新增 `src/voiceime/wasapi_capture.h`：`WasapiCapture` 通过 IMMDeviceEnumerator 选设备（默认设备或 eCapture 枚举序号），`IAudioClient::Initialize` 支持共享模式（`AUTOCONVERTPCM | SRC_DEFAULT_QUALITY` 转 16k 单声道 16bit PCM）与可选独占模式（先 `IsFormatSupported` 校验 16k PCM，不支持/失败自动回退共享）；`IAudioCaptureClient` 读包转 float，处理 SILENT 标记。
   - `RecorderThread` 改为先 `CoInitializeEx`，`audio_backend != wavein` 时优先 WASAPI，打开失败记录日志并回退原有 waveIn 路径；录音 RMS 电平与队列逻辑抽成 `pushFloats` 共用；启动日志记录实际后端。
   - `build.sh` 追加 `-lole32 -lmmdevapi -luuid`；头文件在唯一包含 TU 定义 `INITGUID` 解决 CLSID/IID 符号。
   - 新增配置 `audio_backend=auto|wasapi|wavein`、`wasapi_exclusive=0|1`（默认 auto/关闭，写入 `EnsureDefaultConfig` 与 `package/config.default.ini`）。
4. P2-3 学习词库纳入导出：
   - `ExportWordbook` zip 新增 `learned_hotwords.txt`：存在则复制 `%APPDATA%\XuyuanIME\learned_hotwords.txt`，不存在写注释占位。
   - `DoImport` 解压 zip 时先读取 `learned_hotwords.txt`，解析完成后按行去重追加回数据目录（去掉 BOM、跳过 `#` 注释空行），状态栏显示「学习词库 +N」。
   - 词库页帮助文案与 `ExportWordbook` 注释同步更新。
5. P2-4 配置热重载/DIY：
   - `LoadBehaviorFromIni` 额外热重载 `paste_mode`、`append_space`、`voice_commands`；与原有 punct_mode / learn_corrections / live_commit / spoken_cleanup / 语音条 [ui] 外观热重载一起，设置中心保存后 800ms 定时器检测 config.ini mtime 自动生效。
   - 仍需重启的项目（热键、模型、hotwords_bias、input_device、audio_backend、wasapi_exclusive、endpoint_silence）写入文档与进度边界。
6. P2-5 小工具扩展：
   - `src/ime/tool_candidates.h` 新增 `ToolParseDate`（支持 `YYYY-MM-DD` / `YYYY/MM/DD` / `YYYY.MM.DD` / 中文 `YYYY年M月D日`，含闰年与月份天数校验）、`ToolDaysFromCivil`（Howard Hinnant 算法，纯整数无时区/时区库依赖）、`ToolDateDiff`（输出「N 天」与「N 周 M 天」，反向为负；在单位换算/算术之前判定）。
   - 既有单位换算多目标（`5kg=` → 10 斤 / lb / g）保持不变，回归测试覆盖；汇率（需联网）与剪贴板历史未做。
7. 设置界面与默认配置：`kVersion=3.4.0`；新增 `IDC_V_CMD` 复选框（语音页 y306 三开关一行）；`LoadIntoUi`/`SaveAll` 读写 `voice_commands`；关于页内置更新记录加 v3.4.0；`package/config.default.ini` 注释化补齐三个新键。
8. 复查修 bug：
   - 日期差初版符号方向写反（`-364 天`），修正为 `ToolDaysFromCivil(y1)-ToolDaysFromCivil(y2)`，并补正反向/闰年/中文日期断言。
   - 测试中 `_wtoi` 在 Linux 头文件不可用，改 `wcstol`。
   - `ShowToast` 前置声明与定义重复默认参数导致重定义报错，去掉定义处默认值。
   - WASAPI GUID 未实例化导致链接 undefined symbol，头文件加 `INITGUID`。
   - 学习词库导入写回时 BOM 可能导致重复，读写前统一剥离 `U+FEFF`。
9. 验证：`test_voice_p2` 29/29、`test_voice_p1` 57/57、`test_voice_core` 48/48、引擎自检 pass=71 fail=0；`bash scripts/build_ime.sh` 与 `bash src/voiceime/build.sh` 通过（产物大小见 PROGRESS-v3.4.md）。
10. 打包推送：组装 `stage/XuyuanIME-v3.4.0`（207 MB）并压缩为 `XuyuanIME-v3.4.0.zip`（147,355,090 B，SHA256 `cd92ae7c4dcbd0232b997a29e79031103d7c6f5272efe56d5c56cf6c87207a45`）；同步包 `sync-v3.4.0.zip`（231,005 B）推送 main（同步提交 `87f01302`），Release v3.4.0 创建成功且附件 SHA256 校验一致，临时 workflow 清理提交 `ae40f3e9`。首次临时 workflow 大附件下载久未完成，拆分「先同步再大文件多连接下载」的 workflow 后成功（下载步骤 4m18s）；旧运行会因非快进推送失败，不影响仓库与 Release。
