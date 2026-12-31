# XuyuanIME · 许愿输入法 ⌨️🎤

**A fully self-built, 100% local & offline Windows Pinyin + voice IME with an AI brain.**

No skins on top of someone else's IME, no third-party IME host, no cloud API. TSF text service, Pinyin engine, context language model, offline streaming speech recognition and a DIY candidate window — all written by hand (C++17, MIT).

Type `jintiantianqihenhao` → `今天天气很好`; commit `今天` → the candidate window predicts the next word (`晚上 / 早上 / 生日 / 中午 …`); tired of typing? Hit one hotkey and just talk.

> ⭐ If it makes you feel "an IME can do that?", a Star is the best push for this project.

## Download

[Releases · v3.4.0](https://github.com/HongJintao/XuyuanIME/releases/tag/v3.4.0) — single asset `XuyuanIME-v3.4.0.zip` (~150 MB): self-built IME + offline voice bar + model + install / backup / uninstall scripts + source + hot-word feed.

1. Unzip, run `install.bat` (accept UAC; old VoiceIME data in `%APPDATA%\VoiceIME` is migrated to `%APPDATA%\XuyuanIME`).
2. Press `Win+Space` in any text box and pick **许愿输入法**.
3. Type `nihao` → Space to commit; press `1-9` after committing to try predictive association.

## What's new in v3.4.0

- **Voice commands** (default on) — say a whole-sentence command: 换行 / 新段落 / 删除上句 / 发送 (newline, new paragraph, delete last utterance, send); executes the action instead of typing the words. Only triggers when the entire final utterance is a command; `voice_commands`.
- **WASAPI capture with fallback** — prefers WASAPI shared mode (16 kHz mono via AUTOCONVERTPCM), optional exclusive mode with `wasapi_exclusive=1`; falls back to waveIn automatically. `audio_backend=auto|wasapi|wavein`.
- **Wordbook zip includes learned words** — exported zip now contains `learned_hotwords.txt`; importing merges it back with deduplication.
- **Hot reload** — `paste_mode`, `append_space`, `voice_commands` now reload with the existing punctuation / learning / streaming / cleanup / voice-bar style hot reload.
- **Date difference tool** — `2026-12-31 - 2026-01-01=` → `364 天` / `52 周 0 天`; supports `-`, `/`, `.` and Chinese date formats.

## What's new in v3.3.0

- **Streaming voice commit** — in push-to-talk mode, only the stable prefix across frames is committed while you speak; the final pass reconciles with the polished text and backspaces to fix mismatches.
- **Spoken-text cleanup** — optional local rules strip filler words, merge stutters, and honor self-corrections (`不对，改成…`); off by default.
- **Candidate-bar mini tools** — inline math (`2200+167+15=`), unit conversion (`5kg=`, `36c=`), `date=` / `time=` / `week=`, `rq` / `sj` / `xq`, and emoji/punctuation candidates (`weixiao` → 😊).

## What's new in v3.2.0

- **Punctuation engine** — four modes: full punctuation, sentence-end only, space, off; hot-reload on save.
- **Hold-to-talk** — default Right Alt: hold to talk, release to commit; configurable or `off`.
- **Hot-word bias + correction learning** — pre-ASR hot-word biasing and `Ctrl+Alt+L` to remember a corrected word.

## What's new in v3.1.0

- Association count / min probability / min length configurable; candidate box dismisses on outside click.
- `Shift+letter` outputs uppercase English in non-composition state.
- Focus loss commits the current first candidate instead of dropping half-typed input.

## What's new in v3.0.0

- **Predictive association** — after committing a word, context-bigram predictions appear; pick with `1-9`, chain them, keep writing.
- **DIY look** — candidate window & voice bar: font, size, corner radius, padding, gaps, opacity, colours; 5 candidate themes + 3 voice-bar themes (settings UI or plain `settings.ini`).
- **Wordbook system** — export your user dictionary as `.zip` (`词库.md` + `user_dict.tsv` + `hotwords.txt` + `learned_hotwords.txt`) or `.md`; import `.zip/.md/.txt/.tsv`; one-click online update of a hot-word feed (`dicts/hotwords_feed.txt`) from a configurable URL.
- **Pro interfaces** — swap any sherpa-onnx streaming model by editing `config.ini` (`model_dir`, encoder/decoder/joiner/tokens, decoding method, beam paths, provider); engine knobs `max_cands`, `lm_lambda`, `assoc`.
- **Settings center** — 6 tabs: Input / Appearance / Wordbook / Voice / Advanced / About (version, build date, license, changelog).
- **Voice bar** — live input-level meter, "open settings…" tray item, device / endpoint / hotkey settings.
- **Win+H attempt** — optional `intercept_win_h=1` low-level keyboard hook: swallows `Win+H` and opens the XuyuanIME voice bar instead of Windows voice typing. There is **no public API** to take over the on-screen keyboard's microphone button itself; it is private shell UI that (on Win11) triggers system voice typing. If your build's touch keyboard does not send `Win+H`, it cannot be intercepted — that's an honest boundary, not a missing feature.
- Renamed from VoiceIME to **许愿输入法 / XuyuanIME**.

## Status (honest)

- Engine self-test `XuyuanIME-IME-Selftest.exe`: **71/71 pass** (Linux build); Windows real-device validation for v3.3/v3.4 interactions (WASAPI capture, voice command key injection, zip learning-word import/export) is still pending.
- Pure-logic unit tests: `tests/test_voice_core.cpp` 48/48, `tests/test_voice_p1.cpp` 57/57, `tests/test_voice_p2.cpp` 29/29.
- v2 screenshots in the README were captured on a real Windows 11 machine. The new v3 UI screenshots and click-through tests are pending.

## Build (Linux → Windows cross compile)

See [docs/BUILD.md](docs/BUILD.md). Architecture: [docs/ARCHITECTURE-v2.md](docs/ARCHITECTURE-v2.md). FAQ: [docs/FAQ.md](docs/FAQ.md).

## License

MIT for the original source (`src/`, scripts, docs). Third-party components and data sources: [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).
