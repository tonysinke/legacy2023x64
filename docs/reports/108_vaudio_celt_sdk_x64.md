# 108 · x64 `vaudio_celt` 语音编解码恢复（Source SDK 2013 x64 模块）

- 日期：2026-12-15
- 关联：报告 107（语音编解码缺失发现）、报告 96（客户端运行环境）
- 状态：**测试运行已部署 Source SDK Base 2013 Multiplayer 自带的 x64 `vaudio_celt.dll`；引擎成功加载并初始化默认语音编解码，`Unable to load voice codec 'vaudio_celt'. Voice disabled.` 归零。`vaudio_speex` x64 仍缺，实际麦克风/联机语音传输尚未测试。**

## 一、调查

- 引擎 `engine/audio/private/voice.cpp` 通过 `FileSystem_LoadModule(<codec>)` 加载语音模块，调用 `CreateInterface(pCodecName, NULL)` 取得 `IVoiceCodec`，再以 `VOICE_CURRENT_VERSION=3` 调用 `Init(3)`；`sv_voicecodec` 默认为 `vaudio_celt`。
- 仓库的 `src\engine\voice_codecs\celt` 只有 `vaudio_celt.vpc` 与 `voiceencoder_celt.cpp`，没有 VPC 引用的 `source\libcelt`，全树也找不到 `libcelt.lib` 或 CELT 源码；无法从现有快照重建 `vaudio_celt`。Speex 目录有完整源码，但同样没有 x64 `libspeex.lib`。
- 在本机已安装的 Source SDK Base 2013 Multiplayer 中找到 x64 `bin\x64\vaudio_celt.dll`（280,672 字节，SHA-256 `2863a03ec9a47119110442843b7f010a0dfb1497417719640c0d1ce693285129`）：
  - Machine `0x8664`；
  - 导出 `CreateInterface` 及完整 `celt_*` 函数集，与 CS:GO x86 celt 的导出形态一致；
  - 字符串含一致的 `IVoiceCodec`、`VoiceCodec_Frame`、`VoiceEncoder_Celt` 类名；
  - 导入 `tier0.dll` 与 `KERNEL32.dll`；所需 `tier0.dll` 导入全部存在于测试运行的 `tier0.dll`（测试运行中的 tier0 有 544 个导出）。

## 二、部署

- 来源：`D:\steam\steamapps\common\Source SDK Base 2013 Multiplayer\bin\x64\vaudio_celt.dll`
- 部署到：
  - 测试运行：`D:\csgo_x64test_dsh\bin\x64\vaudio_celt.dll`
  - 工作副本：`work\fullbuild\csgo_legacy\game\bin\x64\vaudio_celt.dll`
- 测试运行此前没有 x64 `vaudio_celt.dll`，因此没有备份旧文件；Source SDK 原始文件未修改。
- 这是已安装资产中的现成 x64 模块，不是从仓库 CELT 源码重建的产物；具体 CELT 版本与 2023 官方 x86 模块是否逐位一致未确认。

## 三、实机验证

### 3.1 `de_dust2` 本地局（40 秒）

- 参数：`-console -condebug -insecure -novid -worldwide -d3d9ex -windowed -noborder -w 1280 -h 720 +map de_dust2`。
- 进程存活（pid 14016），CPU 约 100.3 秒，工作集约 2.52 GB；运行中进程模块列表包含 `vaudio_celt.dll`、`vaudio_miles.dll` 和 `engine.dll`。
- 新日志：40,561 字节、772 行；`Unable to load voice codec`：**0**；`Voice disabled`：**0**（部署前为 1 行）。
- 其他计数：`Failed to load sound`：0；`Failed to init phonon`：1；`Engine Error`：0；`Host_NewGame`：2；`de_dust2`：8。
- 对比：报告 107 进图日志为 40,552 字节/772 行，其中有 `Unable to load voice codec 'vaudio_celt'. Voice disabled.`；本轮该行消失。

两轮验证结束时无 csgo_win64/srcds_x64 残留进程。测试运行当前模块状态：engine `06071e60...`、client_panorama `e26fa692...`、vaudio_miles `5436473e...`、vaudio_celt `2863a03e...`、server 原版 `9f6403f0...`。

## 四、边界与下一步

- 本次验证了语音编解码模块能够被引擎加载并初始化；没有麦克风输入、语音包发送/接收或联机语音互通测试，不能据此证明语音数据链路完整可用。
- `vaudio_speex` x64 仍缺失；默认为 `vaudio_celt`，当前语音入口已不再报 Voice disabled。若未来需要 Speex 兼容，可评估用仓库中 Speex 源码构建 x64 静态库和模块。
- 真实 x64 Steam Audio 2.x（phonon）仍缺，空间音频/HRTF 仍不可用；phonon 保持一次性失败降级。
- 本地化警告（主菜单 14、进图 36）、材质警告、`code.pbin` 签名/`panorama.dll` 源码重建、NVAPI 策略、其余 x64 模块和源码回填仍未完成。
- 目标“23版x64全面补齐”尚未达到，继续保持 active。

## 五、产物

- `work\src_backfill\deploy_round8_vaudio_celt.csv`
- `work\x64test\voicecodec\vaudio_celt.dll`
- `work\x64test\voicecodec\voicecodec_info.txt`
- `work\x64test\voicecodec\console_vaudio_celt_dedust2_20261215.log`
- `work\x64test\voicecodec\console_before_celt_dedust2_20261215.log`
- `work\x64test\voicecodec\voicecodec_evidence.csv`
- 来源模块：`D:\steam\steamapps\common\Source SDK Base 2013 Multiplayer\bin\x64\vaudio_celt.dll`
