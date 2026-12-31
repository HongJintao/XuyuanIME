# 许愿输入法 v3.4.0 发布说明

**主题：会听话 · 稳采集 · 更顺手**

## 本次更新

### 🗣 语音指令（P2-1，默认开）
- 整句说指令直接执行动作，不再把词写进输入框：
  - 「换行 / 回车 / 另起一行 / 下一行」→ 回车
  - 「新段落 / 另起一段 / 新的一段 / 新起一段」→ 两次回车
  - 「删除上句 / 删掉上句 / 删除上一句 / 删掉上一句」→ 退格删除最近一次语音上屏文本
  - 「发送 / 发出 / 发送出去」→ 回车
- 只在整句就是指令时触发（忽略首尾空白与末尾标点），避免混合句误触发；流式已上屏的指令会先退掉再执行
- 设置 → 语音「语音指令」开关；配置 `voice_commands=1`

### 🎚 采集升级：WASAPI 优先 + waveIn 回退（P2-2）
- 新增 WASAPI 采集后端：默认自动优先 WASAPI（共享模式，自动重采样 16k 单声道 16bit）
- 可选独占模式：`wasapi_exclusive=1`，设备不支持 16k 独占或打开失败自动回退共享，再失败回退 waveIn
- 新增 `audio_backend=auto|wasapi|wavein`（默认 auto）；`xuyuan.log` 记录实际后端
- 不改默认设备选择；`input_device=-1` 仍为系统默认麦克风

### 📦 词库导出/导入纳入学习词库（P2-3）
- 导出 zip 新增 `learned_hotwords.txt`（纠错学习词库），与 `词库.md`、`user_dict.tsv`、`hotwords.txt` 一起打包
- 导入 zip 时自动合并其中的学习词库（按行去重，跳过注释）

### 🔁 配置热重载增强（P2-4）
- `paste_mode` / `append_space` / `voice_commands` 改为热重载：设置中心保存后语音条自动生效
- 原有标点风格、纠错学习、流式上屏、口语整理、语音条外观保持热重载
- 热键、模型、热词偏置、采集设备/后端、断句时长仍需重启语音条

### 🧮 小工具扩展（P2-5）
- 日期差：输入 `2026-12-31 - 2026-01-01=` → 候选 `364 天`、`52 周 0 天`
- 支持 `YYYY-MM-DD` / `YYYY/MM/DD` / `YYYY.MM.DD` / `YYYY年M月D日`，含闰年校验；反向结果为负数
- 既有行内计算、单位换算、`date=` / `time=` / `week=`、`rq/sj/xq`、emoji/标点候选保持不变

## 配置新增（config.ini `[general]`）
- `voice_commands=1` 语音指令（0 关闭）
- `audio_backend=auto` 采集后端：`auto` | `wasapi` | `wavein`
- `wasapi_exclusive=0` 1 = 尝试 WASAPI 独占（失败自动回退）

## 测试与验证
- Linux 纯逻辑单测 `tests/test_voice_p2.cpp`：29/29 通过
- 回归：`tests/test_voice_p1.cpp` 57/57、`tests/test_voice_core.cpp` 48/48、引擎自检 71/71
- llvm-mingw 交叉编译通过：IME DLL / 设置中心 / TSF 注册器 / 自检程序 / 语音条
- 说明：WASAPI 实际采集、语音指令按键注入、词库 zip 导入导出需 Windows 真机复测

## 升级方式
1. 退出旧版语音条与设置窗口
2. 解压覆盖到原目录（保留 `config.ini` 与 `dict\`）
3. 重新运行 `install.bat`（或 `XuyuanIME-IME-Setup.exe register`）让新 DLL 生效并重启占用输入法的窗口
