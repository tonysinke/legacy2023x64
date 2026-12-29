# 106 · phonon 初始化失败守卫、engine v143 构建与实机验证

> 更新（报告 107）：主菜单音乐加载失败的直接原因是测试运行缺少 x64 `vaudio_miles.dll`；已构建并部署 FFmpeg 版，主菜单 `Failed to load sound`/`mainmenu.mp3` 归零，日志进一步降至 12,099 字节/160 行。

- 日期：2026-12-15
- 关联：报告 96（phonon 占位/主菜单音乐）、报告 104（client_panorama 重建与实机环境）、新目标“23版x64全面补齐”
- 状态：**`SetupPhononContext()` 已加入一次性失败守卫；`engine.dll` 用 VS2022/v143 重新构建并部署到测试运行；主菜单和 `de_dust2` 实测通过，`Failed to init phonon` 从 34,296/35,142 次降至每进程 1 次。真实 x64 Steam Audio 仍未接入，主菜单音乐缺失仍在。**

## 一、先期调查

### 1.1 `code.pbin` 签名问题

- `csgo\steam.inf` 的 `PatchVersion=1.38.8.1`，`VerToInt("1.38.8.1")` 得到 `13881`，与 `code.pbin` 尾部 build=13881 一致；`src\devtools\bin\certificates\panoramapack_v2.public.h` 首行注释也标明它是“Official Legacy panorama.dll PAN2 public key”。因此 build 检查通过，失败点是资源签名校验。
- 本地 `code.pbin`（官方安装、测试运行、`D:\zhuomian\csgobak\csgo\csgo\panorama\code.pbin`、`D:\zhuomian\csgobak\panorama_pbin_20261214\code.pbin`）哈希全部为 `88621F42…7FDAE`，没有找到带有效原始签名的副本；没有私钥也无法重新签名。因此本轮没有移动 `panorama.dll` 的 V2 签名二进制补丁，pbin 问题保持原状。

### 1.2 真实 x64 Steam Audio 可用性

- 官方 CS:GO Legacy `bin\phonon.dll` 是 x86（Machine 0x14c），25,159,968 字节，导出 91 个旧版 Steam Audio 函数；端口 `phonon.lib` 需要其中 12 个 `iplCreate*/iplDestroy*/iplApply*/iplFinalize*/iplSetSceneMaterial` 符号。
- CS2 安装中有 x64 `phonon.dll`（53,322,904 字节，418 个导出）、`phonon4.dll`（616 个导出）、`steamaudio.dll`（6 个导出），但三者都不含上述 12 个旧 API 符号，不能直接替换该端口依赖的 Steam Audio 2.x。
- extra-pak ZIP、CS:GO 安装与备份目录没有找到其他旧版 x64 phonon；因此本轮无法直接接入真实 x64 Steam Audio，选择修正现有失败降级路径。

## 二、源码改动

工作副本：`src\engine\audio\private\snd_wave_data.cpp`

- 在匿名命名空间新增 `bool g_bPhononInitFailed = false;`。
- `SetupPhononContext()` 在原有 `if (g_phononContext) return;` 之后增加失败短路：
  ```cpp
  if (g_bPhononInitFailed)
  {
      return;
  }
  ```
- `iplCreateBinauralRenderer` 失败时设置 `g_bPhononInitFailed = true;`，并继续保留原有的 `snd_hwcompat.SetValue(true)` 兼容模式降级。

效果：`S_Update_()` 每帧调用 `StartPhononThread()` 时，不会再反复调用 `iplCreateBinauralRenderer` 和打印失败；没有伪造 phonon 句柄，音频仍走原有的硬件兼容/非 HRTF 回退路径。

补丁/备份：

- `work\src_backfill\snd_wave_data.cpp`、`snd_wave_data.cpp.orig`、`snd_wave_data_phonon_guard.patch`
- 工作副本备份：`snd_wave_data.cpp.prePhononGuard`
- 源文件非 UTF-8；修改使用字节级替换，未改变原有字节编码；补丁共 29 行。

## 三、engine v143 构建

- 工程：`src\engine\engine_win64.vcxproj`，Release|x64，`PlatformToolset=v143`，SDK `10.0.19041.0`；禁用预构建/后构建/预链接事件。
- `MSBUILD_EXIT=0`；日志确认 `snd_wave_data.cpp` 被重新编译并成功链接。
- 输出：`engine.dll` **7,546,880 字节**，SHA-256
  `06071e60caf63071f7a165e9e31e9a698d63bc89b4285a36e52c82cbab83245e`；`engine.pdb` 52,391,936 字节。
- 构建日志：`engine_v143_build_phonon.log`（6,152,160 字节，0 error；包含既有 C4819 等 warning）。

## 四、实机验证

测试运行：`D:\csgo_x64test_dsh`。新 engine.dll 已部署；原 engine.dll（SHA-256 `bd76090b...`）备份为
`bin\x64\engine.dll.bak_prePhononGuard_20261215`。测试运行当前使用客户端 SHA `e26fa692...`，server 仍为原版。

### 4.1 主菜单（30 秒）

- 参数：`-console -condebug -insecure -novid -worldwide -d3d9ex -windowed -noborder -w 1280 -h 720`。
- 进程存活（pid 11672），窗口标题 `Counter-Strike: Global Offensive`，CPU 约 34.1 秒。
- 新日志：65,721 字节、581 行；`Failed to init phonon`：**1**（报告 104 旧日志：34,296；5,259,262 字节、68,749 行）。
- `Cannot queue for match on unknown game mode`：0；`Engine Error`：0；`strdup`：0；`Unable to localize`：14。
- 主菜单音乐缺失仍存在：`%music\halflife_alyx_01\mainmenu.mp3` 的 “File is missing from disk or is invalid” 出现 **423** 行。

### 4.2 `de_dust2` 本地局（40 秒）

- 参数在主菜单参数基础上加 `+map de_dust2`。
- 进程存活（pid 5196），CPU 约 87.5 秒，工作集约 2.45 GB；日志出现 `Host_NewGame` 2、`de_dust2` 8，以及 `ChangeGameUIState: ... -> CSGO_GAME_UI_STATE_INGAME`、`Redownloading all lightmaps`。
- 新日志：40,651 字节、772 行；`Failed to init phonon`：**1**（旧日志：35,142；5,321,883 字节、70,366 行）。
- `Engine Error`：0；`Cannot queue for match on unknown game mode`：0；`Unable to localize`：36；音乐缺失 1 行。

两轮运行结束后已无 csgo_win64/srcds_x64 进程。engine.dll 新产物保留在测试运行，原版在备份中。

## 五、边界与下一步

- 失败守卫解决的是“每秒重试 + 日志刷屏”，不是恢复真实空间音频：x64 仍没有可用的 Steam Audio 2.x，HRTF/遮挡效果仍不可用，实际可听音频未做主观验证。
- 主菜单音乐文件加载失败仍在，且现在是新的主要日志噪声（30 秒 423 行）；下一步应检查 `vaudio_miles.dll`（x64 是否缺失）、VPK 挂载与 `%music\...` 搜索路径，或改用 2023 资产中的有效菜单音乐路径。
- `code.pbin` 签名失败仍需要原始有效资源/私钥或源码级受控兼容策略；当前测试运行继续使用 `panorama.dll` 二进制签名补丁，`panorama.dll` 尚未从源码重建。
- 其余 x64 模块（panorama、materialsystem、shaderapidx9 等）尚未全部按 v143 重建；测试运行 server 仍是原版，V3 server 尚未部署；V1/V2/V4/V5、V6 数值回退、V7/V8/V10 等源码回填仍未完成。
- 目标“23版x64全面补齐”尚未达到，继续保持 active。

## 六、产物

- 源码：`work\src_backfill\snd_wave_data.cpp`、`snd_wave_data.cpp.orig`、`snd_wave_data_phonon_guard.patch`
- 台账：`work\src_backfill\backfill_round6_phonon_guard.csv`
- 构建：`work\x64test\enginebuild\engine.dll`、`engine.pdb`、`engine_v143_build_phonon.log`
- 日志：`work\x64test\enginebuild\console_phononguard_mainmenu_20261215.log`、`console_phononguard_dedust2_20261215.log`
- 证据：`work\x64test\enginebuild\enginebuild_evidence.csv`
- 测试运行备份：`D:\csgo_x64test_dsh\bin\x64\engine.dll.bak_prePhononGuard_20261215`
