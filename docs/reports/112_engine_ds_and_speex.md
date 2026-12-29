# 112 · `engine_ds.dll` 源码重建与 x64 `vaudio_speex` 语音编解码补齐

- 日期：2026-12-15
- 关联：报告 106（engine phonon 守卫）、报告 108（vaudio_celt 恢复）
- 状态：**`engine_ds.dll` 已用 v143 重建并部署；当前 `srcds_x64` 实测加载的是 `engine.dll` 而非 `engine_ds.dll`，专用服务器重试冒烟已恢复完整基线。x64 `vaudio_speex.dll` 已由仓库 Speex 源码与 `voice_codec_frame.cpp`/`VoiceEncoder_Speex.cpp` 构建，引擎以 `+sv_voicecodec vaudio_speex` 成功加载并进入 `de_dust2`；实际麦克风/联机语音传输尚未测试。**

## 一、`engine_ds.dll` 重建

- 工程：`src\engine_ds\engine_ds_win64.vcxproj`，Release|x64，`PlatformToolset=v143`，SDK `10.0.19041.0`。
- `MSBUILD_EXIT=0`；`snd_wave_data.cpp` 重新编译（共享报告 106 的 phonon 一次性失败守卫），输出：
  - `engine_ds.dll` **7,546,880 字节**，SHA-256
    `19458e2547e25ef96e9331df46ec2e7d5b6d2afa9b4759b762eae52fe41937be`
  - `engine_ds.pdb` 52,391,936 字节
  - 构建日志 6,451,887 字节
- 已部署到测试运行 `bin\x64\engine_ds.dll` 并同步到工作副本 `game\bin\x64`。
- **实测发现**：运行 `srcds_x64.exe` 时进程模块列表显示加载 `engine.dll`、`server.dll`、`tier0.dll`，并未加载 `engine_ds.dll`；`src\dedicated_main\main.cpp` 虽注释提到 `engine_ds.dll`，当前测试运行的可执行路径实际使用 `engine.dll`。因此 `engine_ds.dll` 本轮仅完成源码重建/部署，未在当前 srcds 路径中被使用。
- 专用服务器重试：25 秒时进程存活，stdout 20,602 字节，SHA-256
  `8bb0c435a46c30a73d47bd07d2105a1d21ad4a0b03ebdfcccd1bcb01e5dd89f9`，与基线逐字节一致；`Host_NewGame` 2。首次 15 秒运行时遇到既有 `CTextConsoleWin32::GetLine` 模态，stdout 仅 3,011 字节；重试后完整加载。

## 二、x64 `vaudio_speex` 构建

- 仓库只有 Speex C 源码，没有 x64 `libspeex.lib`；`src\engine\voice_codecs\celt` 无 CELT 源码，但 Speex 源码完整。
- 使用 VS2022/v143 编译 `speex\source\libspeex` 中 29 个 C 源（排除 `testenc*.c`）生成：
  - `libspeex.lib` 278,368 字节，29 个 `.obj`；编译 `CL_EXIT=0`、`LIB_EXIT=0`。
- 模块代码：
  - 仓库 `src\engine\voice_codecs\frame_encoder\voice_codec_frame.cpp`
  - 仓库 `src\engine\voice_codecs\speex\VoiceEncoder_Speex.cpp`
  - 最小接口注册入口 `vaudio_speex_entry.cpp`：`VoiceEncoder_Speex.cpp` 已通过 `EXPOSE_INTERFACE_FN(CreateSpeexVoiceCodec, IVoiceCodec, "vaudio_speex")` 注册；入口只实现 `InterfaceReg` 注册表和 `CreateInterface`，避免引入 `tier1/interface.cpp` 的 `V_str*` 依赖。编解码实现仍全部来自仓库。
  - 编译宏包含 `COMPILER_MSVC`、`WIN32`、`_WINDOWS`、`PLATFORM_64BITS`、`SPEEX_EXPORTS` 等；链接 `libspeex.lib`、`tier0.lib`。
- 产物：`vaudio_speex.dll` **284,160 字节**，SHA-256
  `ed07340636a63df4f96b34b4539f4fc0738fb599de66afe641507b2627736e19`；Machine `0x8664`，仅导出 `CreateInterface`，仅导入 `KERNEL32.dll`。
- 已部署到测试运行 `bin\x64\vaudio_speex.dll` 并同步到工作副本 `game\bin\x64`。

## 三、验证

### 3.1 工厂函数

- 使用 Python `ctypes` 加载测试运行的 `vaudio_speex.dll`，调用
  `CreateInterface("vaudio_speex", &returnCode)`，返回非空指针、`returnCode=0`，确认接口注册和工厂路径可用。

### 3.2 引擎加载（`+sv_voicecodec vaudio_speex`）

- 参数：`-console -condebug -insecure -novid -worldwide -d3d9ex -windowed -noborder -w 1280 -h 720 +sv_voicecodec vaudio_speex +map de_dust2`。
- 进程存活（pid 20092），CPU 约 116.4 秒，工作集约 2.53 GB；模块列表确认加载 `vaudio_speex.dll`、`vaudio_miles.dll`、`server.dll`、`client_panorama.dll`、`engine.dll`，此时未加载 `vaudio_celt.dll`（默认 celt 已通过 `sv_voicecodec` 切换）。
- 日志：43,216 字节/802 行；`Unable to load voice codec` 0、`Voice disabled` 0、`Engine Error` 0、`Failed to init phonon` 1、`Host_NewGame` 2、`de_dust2` 8、`Unable to localize` 36。
- Speex 运行期间 stderr 出现 `warning: Unknown nb_ctl request: 4`（多次），未阻止初始化或地图运行；这是当前 Speex 库/引擎控制请求兼容性警告，后续可核对具体 ctl 项。
- 测试运行未改动 `sv_voicecodec` 默认值；默认仍为 `vaudio_celt`，`vaudio_speex` 仅在显式 cvar 下使用。

测试运行当前音频模块：`vaudio_celt.dll`（`2863a03e...`）、`vaudio_miles.dll`（`5436473e...`）、`vaudio_speex.dll`（`ed073406...`）；engine_ds `19458e25...` 已部署但当前 srcds 实际加载 `engine.dll`（`06071e60...`）。

## 四、边界与下一步

- x64 语音编解码模块至此齐备（miles/celt/speex），但实际麦克风采集、语音包发送/接收和联机互通仍未测试；Speex 的 `nb_ctl` 警告和与官方 2023 Speex 版本的一致性仍需核对。
- `engine_ds.dll` 是否被其他未测试的可执行路径使用需进一步确认；当前 `srcds_x64` 用 `engine.dll`，专用服务器重试已通过基线冒烟。
- 本地化警告（14/36）、材质/商店 VGUI/贴纸/BotProfile/粒子兼容警告仍在；真实 x64 NVAPI SDK 与真实 x64 Steam Audio/phonon 仍缺；V3/V6/V9 行为路径、V6 数值回退及 V1/V2/V4/V5、V7/V8/V10 等源码回填仍未完成。
- 目标“23版x64全面补齐”尚未达到，继续保持 active。

## 五、产物

- `work\src_backfill\deploy_round12_engine_ds_speex.csv`
- `work\x64test\enginedsbuild\engine_ds.dll`、`engine_ds.pdb`、`engine_ds_v143_build_phononguard.log`
- `work\x64test\enginedsbuild\srcds_engine_ds_phononguard_retry_stdout.log`、`srcds_engine_ds_phononguard_first_early_modal_stdout.log`
- `work\x64test\speexbuild\vaudio_speex.dll`、`libspeex.lib`、`vaudio_speex_entry.cpp`
- `work\x64test\speexbuild\build_libspeex.bat`、`build_vaudio_speex_entry.bat`、编译日志
- `work\x64test\speexbuild\console_vaudio_speex_dedust2_20261215.log`、`vaudio_speex_test_summary.txt`
- `work\x64test\enginedsbuild\enginedsbuild_evidence.csv`、`work\x64test\speexbuild\speexbuild_evidence.csv`
