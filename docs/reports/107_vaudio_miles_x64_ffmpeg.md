# 107 · x64 `vaudio_miles`（FFmpeg MP3）构建部署与主菜单音乐修复

> 更新（报告 108）：报告 107 中仍缺的 x64 `vaudio_celt` 已用本机 Source SDK Base 2013 Multiplayer 的 `bin\x64\vaudio_celt.dll` 恢复；进图日志的 `Unable to load voice codec` / `Voice disabled` 已归零。`vaudio_speex` x64 仍缺。

- 日期：2026-12-15
- 关联：报告 96（主菜单音乐加载失败）、报告 106（engine phonon 守卫与日志基线）
- 状态：**x64 `vaudio_miles.dll` 已用现有 FFmpeg 源码以 VS2022/v143 构建并部署；主菜单 MP3 音乐加载失败消失，主菜单日志从 65,721 字节/581 行降到 12,099 字节/160 行。真实空间音频（phonon）与语音编解码（vaudio_celt/vaudio_speex）仍未恢复。**

## 一、根因

- 测试运行 `bin\x64` 没有 `vaudio_miles.dll`；官方 CS:GO Legacy 只有 x86 的 `bin\vaudio_miles.dll`（96,616 字节），以及同目录下 `vaudio_celt.dll`、`vaudio_speex.dll` 两个 x86 编解码模块。
- 仓库已有 `tools\vaudio_miles\vaudio_ffmpeg.cpp`，注释明确说明：引擎通过 `FileSystem_LoadModule("vaudio_miles")` 加载 `VAudio002` 接口；所有 `.mp3`（音乐盒、主菜单音乐）都走 `IVAudio::CreateMP3StreamDecoder()`；缺少该模块时每个 MP3 都会报 `SE_CANT_CREATE_MIXER`（日志形式为 `File is missing from disk or is invalid.`），而 WAV 音效不受影响。
- 现有 `tools\build_vaudio_miles_x64.cmd` 调用的是 VS2015 工具链，且当前工作区路径含非 ASCII 字符；本轮改用 VS2022/v143 并在 ASCII junction `D:\csgo_fullbuild_dsh` 下构建，源码本身未修改。

## 二、构建与部署

- 源文件：`tools\vaudio_miles\vaudio_ffmpeg.cpp`（111 KB 左右的 FFmpeg-backed `VAudio002`/`IVAudio` 实现，未修改）。
- 编译：VS2022 `vcvars64.bat`；`cl /LD /O2 /MT /EHsc /W3 /wd4819 /I... /link /LIBPATH:... avcodec.lib avutil.lib swresample.lib`。
- 产物：`vaudio_miles.dll` **111,104 字节**，SHA-256
  `5436473e955770db8b4a6f854409fb250f2b5e276392cfd0e3628c5c484427cb`。
- PE 检查：Machine `0x8664`，导出 `CreateInterface`；导入 `avcodec-62.dll`、`avutil-60.dll`、`swresample-6.dll`、`KERNEL32.dll`。
- 部署：
  - 测试运行：`D:\csgo_x64test_dsh\bin\x64\vaudio_miles.dll`
  - 工作副本源码树：`work\fullbuild\csgo_legacy\game\bin\x64\vaudio_miles.dll`
  - 测试运行原文件不存在，因此没有旧文件备份。
- 构建记录与批处理脚本：`work\x64test\audiobuild\build_vaudio_miles_v143.bat`、`vaudio_miles_build_info.txt`。

## 三、实机验证

测试运行当前：`engine.dll` SHA `06071e60...`、`client_panorama.dll` SHA `e26fa692...`、`server.dll` 原版 SHA `9f6403f0...`。

### 3.1 主菜单（30 秒）

- 参数：`-console -condebug -insecure -novid -worldwide -d3d9ex -windowed -noborder -w 1280 -h 720`。
- 进程存活（pid 9408），标题 `Counter-Strike: Global Offensive`，CPU 约 47.8 秒，工作集约 983 MB。
- 新日志：12,099 字节、160 行；`Failed to load sound`：**0**；`halflife_alyx_01`：**0**；`mainmenu.mp3`：**0**。
- 对比：报告 106 加入 phonon 守卫后的主菜单日志为 65,721 字节/581 行，其中音乐缺失 423 行；部署 `vaudio_miles` 后这两类音乐报错全部消失。
- `Failed to init phonon`：1；`Engine Error`：0；`Cannot queue for match on unknown game mode`：0；`strdup`：0；`Unable to localize`：14。

### 3.2 `de_dust2` 本地局（40 秒）

- 参数在主菜单参数基础上加 `+map de_dust2`。
- 进程存活（pid 20168），CPU 约 82.2 秒，工作集约 2.44 GB；日志出现 `Host_NewGame` 2、`de_dust2` 8、`CSGO_GAME_UI_STATE_INGAME`。
- 新日志：40,552 字节、772 行；`Failed to load sound`：**0**；`Failed to init phonon`：**1**；`Engine Error`：0；`Unable to localize`：36。
- 语音相关日志出现：`Unable to load voice codec 'vaudio_celt'. Voice disabled.`，即 x64 仍缺 `vaudio_celt.dll`，语音功能被禁用。

两轮运行结束后无 csgo_win64/srcds_x64 残留进程。`vaudio_miles` 作为新模块保留在测试运行，未回退。

## 四、边界与下一步

- 本轮以日志确认 MP3 文件不再被报告为缺失或解码失败；未做录音/听感级验证，不能从日志直接证明扬声器实际出声质量。
- 真实 x64 Steam Audio 2.x 仍未找到；phonon 仍为首次失败后一次性降级，空间音频/HRTF 不可用。
- 语音编解码尚无 x64 模块：`vaudio_celt.dll`/`vaudio_speex.dll` 仍只有官方 x86 版；仓库有 `src\engine\voice_codecs\celt\vaudio_celt.vpc`、`speex\vaudio_speex.vpc` 及对应源码，下一步应评估/构建 x64 版本以恢复语音功能。
- 主菜单/进图本地化警告（14/36）和材质警告仍在；`code.pbin` 签名仍需原资源或受控兼容方案，`panorama.dll` 尚未源码重建；其余 x64 模块与 V1/V2/V4/V5、V6/V7/V8/V10 等源码回填仍未完成。
- 目标“23版x64全面补齐”尚未达到，继续保持 active。

## 五、产物

- `work\src_backfill\deploy_round7_vaudio_miles.csv`
- `work\x64test\audiobuild\vaudio_miles.dll`
- `work\x64test\audiobuild\build_vaudio_miles_v143.bat`
- `work\x64test\audiobuild\vaudio_miles_build_info.txt`
- `work\x64test\audiobuild\console_vaudio_mainmenu_20261215.log`
- `work\x64test\audiobuild\console_vaudio_dedust2_20261215.log`
- `work\x64test\audiobuild\audiobuild_evidence.csv`
- 源文件仍为 `tools\vaudio_miles\vaudio_ffmpeg.cpp`；构建临时目录 `D:\csgo_fullbuild_dsh\_vaudio_build`
