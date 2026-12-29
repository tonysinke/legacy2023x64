# 113 · 语音编解码模块级回环测试（vaudio_celt / vaudio_speex）

- 日期：2026-12-15
- 关联：报告 108（celt 恢复）、报告 112（Speex x64 构建与引擎加载）
- 状态：**两个 x64 语音编解码模块均通过真实 `IVoiceCodec` 接口的编码/解码回环测试：`CreateInterface`、`Init(3)`、`ResetState`、`Compress`、`Decompress` 全部成功，压缩帧/字节与解码输出非空且非静音。默认 celt/显式 speex 的引擎加载此前已由报告 108/112 验证；实际麦克风采集、语音包网络传输和引擎级对讲仍未测试。Speex Init 仍产生一次 `Unknown nb_ctl request: 4` 警告。**

## 一、本轮其他调查结论

### 1.1 真实 x64 NVAPI

- 源码只有 NVAPI 2016 headers（`src\thirdparty\nvidia\nvapi`）与 7,208 字节桩库 `nvapi.lib`；本机未找到真实的 x64 NVAPI SDK/导入库。
- 系统 `nvapi64.dll` 只有 `nvapi_Direct_GetMethod` / `nvapi_QueryInterface` 两个导出；要恢复真实的驱动配置修复、异步 StretchRect 等，仍需官方 SDK/导入库（或自行实现全部 QueryInterface 包装，本轮无此条件）。
- 项目规则禁止网络下载；本轮未做在线获取。测试运行继续使用报告 110 的源码级 NVAPI 失败降级。

### 1.2 本地化缺失文本

- 复查了 4 组旧语言文件备份（`csgobak`、`csgobot\ts`、两份用户语言包）共 8 个 `csgo_english.txt`/`csgo_schinese.txt` 文件。
- 这些文件均不含 `DemoPlayback_*`、`Scoreboard_*`、`GenericConfirmText_Label`、`matchdraft_phase_action_wait`、`Panorama_CSGO_Spray_Cursor_Hint` 等缺失 token；`legacy_support_text_*` 等少数钥匙仅存在于其它语言。
- 因此本轮未改动语言文件，也未自行编造译文；本地化 14/36 警告保持原状。

## 二、回环测试设计

- 测试程序：`voice_codec_loopback_test.cpp`，使用 VS2022 cl x64 编译为 `voice_codec_loopback_test.exe`。
- 真实接口：按模块导出布局声明 `IVoiceCodec`，通过 `LoadLibraryA`/`GetProcAddress("CreateInterface")` 取得工厂，调用 `Init(3)`（`VOICE_CURRENT_VERSION=3`），再调用 `ResetState`、`Compress`、`Decompress`。
- 数据：0.5 秒 440Hz 16-bit 单声道正弦波；celt 采样率 22050，Speex 采样率 8000。逐样本喂入以便稳定得到压缩帧，最后以 `bFinal=true`、0 样本触发缓冲帧补齐。
- 检验：模块加载、工厂非空、初始化/重置成功、压缩帧数与字节数、解码采样数、解码 RMS 与最大幅度。
- 测试程序路径：`work\x64test\voicecodectest\voice_codec_loopback_test.cpp`。

## 三、结果

测试运行 `TEST_EXIT=0`：

| 模块 | 加载/创建/初始化/重置 | 输入采样 | 压缩帧 | 压缩字节 | 解码采样 | 解码 RMS | 最大幅度 |
|---|---|---:|---:|---:|---:|---:|---:|
| `vaudio_celt` | 全部成功 | 11,025 | 22 | 1,408 | 11,264 | 7,039.50 | 10,727 |
| `vaudio_speex` | 全部成功 | 4,000 | 25 | 500 | 4,000 | 6,564.70 | 12,119 |

- celt 的 11,264 个解码采样来自 22 帧 × 512 采样/帧；由于末帧补齐，比输入 11,025 多 239 个采样，属于正常帧缓冲行为。
- Speex 为 25 帧 × 160 采样/帧 = 4,000 采样；压缩 500 字节（20 字节/帧）。
- 两个模块 `load_error=0`、`last_error=0`，解码输出非静音。
- Speex 的 stderr 有 `warning: Unknown nb_ctl request: 4`（37 字节）；此前引擎内加载也出现该警告。它未阻止初始化、编码或解码，但具体 ctl 请求的版本兼容性仍待核对。

## 四、边界与下一步

- 已证明模块级编码/解码可用，并补充了真实引擎加载/进图证据（报告 112）；仍未覆盖麦克风采集、网络语音包收发、引擎 `Voice_AddIncomingData` 完整链路和多人联机语音。
- Speex 的 `Unknown nb_ctl request: 4` 警告未修；后续应核对 Speex 版本与控制请求枚举，确认是否影响音质/重置行为。
- 真实 x64 NVAPI、真实 x64 Steam Audio/phonon、缺失 token 本地化、材质/商品 VGUI 警告、V3/V6/V9 行为路径和 V1/V2/V4/V5、V6 数值回退、V7/V8/V10 等源码回填仍未完成。
- 目标“23版x64全面补齐”尚未达到，继续保持 active。

## 五、产物

- `work\x64test\voicecodectest\voice_codec_loopback_test.cpp`
- `work\x64test\voicecodectest\voice_codec_loopback_test.exe`
- `work\x64test\voicecodectest\voice_codec_loopback_test_stdout.log`、`voice_codec_loopback_test_stderr.log`
- `work\x64test\voicecodectest\voice_codec_loopback_test_summary.txt`
- `work\x64test\voicecodectest\voicecodectest_evidence.csv`
