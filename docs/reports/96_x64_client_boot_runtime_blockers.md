# 96 · x64 客户端首次实机启动：主菜单、de_dust2 与运行时阻断

> 更新（报告 110）：`shaderapidx9.dll` 已用 v143 重建并部署，NVIDIA 上 NVAPI 初始化失败从 `Error()+return false` 改为一次性 `Warning` 并继续；测试运行的 NVAPI 二进制补丁已移除，主菜单/`de_dust2` 验证通过。真实 NVAPI SDK 仍未接入。

> 更新（报告 104）：`UIEventSet<const char*>` 空保护已回填到 `src\panorama\uievent.cpp`，`panorama_client`/`client_panorama` 已用 VS2022/v143 全量重建；重建客户端以 `-insecure` 启动主菜单和 `de_dust2` 未再因该路径崩溃。

> 更新（报告 106）：`code.pbin` 的 `PatchVersion=1.38.8.1`→`VerToInt=13881` 与 build 一致，失败点是签名；所有本地副本哈希均为 `88621F42…`，暂无可用的未修改资源。`SetupPhononContext()` 已加入一次性失败守卫并由 v143 重建的 `engine.dll` 部署；主菜单/地图的 `Failed to init phonon` 从 34,296/35,142 降至 1，但真实 x64 Steam Audio 与主菜单音乐仍缺失。

> 更新（报告 109）：`panorama.dll` 已用 v143 从源码重建并替换测试运行的 pbin 二进制补丁版；源码仅对当前修改版 `code.pbin`（大小 4,704,516、CRC32 `0xAC1AC976`）在签名失败后放行。主菜单/`de_dust2` 通过；无兼容分支的对照构建以 `0xC0000005` 崩溃，证明兼容分支必需。测试运行当前 `panorama.dll` SHA `8eae0d18...`。

- 日期：2026-12-15
- 环境：隔离测试运行 `work\x64test`（ASCII junction `D:\csgo_x64test_dsh`），只读挂载官方 2023 Legacy 1.38.8.1 资源
- 依据：`work\x64test\csgo\console.log`、`work\x64test\exception_watch.log`、`work\x64test\window_watch.log`、官方 x86 `csgo\console.log` 对比、x64 模块 PDB + llvm-symbolizer、两张实机截图
- 结论：**客户端已首次实机进入主菜单，并进入 `de_dust2` 本地 bot 地图；整体 2023 行为移植目标仍未完成。** 所有改动目前只在测试运行副本；`D:\steam\steamapps\common\csgo legacy` 与 `links\2023_port` 快照源树未修改。

## 一、实机验收结果

### 1.1 启动方式

- 主菜单（不带地图）：

  ```text
  csgo_win64.exe -console -condebug -insecure -novid -worldwide -d3d9ex -windowed -noborder -w 1280 -h 720
  ```

- 本地地图：

  ```text
  csgo_win64.exe -console -condebug -insecure -novid -worldwide -d3d9ex -windowed -noborder -w 1280 -h 720 +map de_dust2
  ```

- 测试运行为 Medium 完整性（DSH 环境需从 High 父令牌启动）；运行目录用 ASCII junction，Unicode 路径会被启动器拒绝。

### 1.2 结果

- **主菜单**：稳定运行超过 20 秒（实际观察超过 30 秒后人工结束）。窗口类名 `Valve001`，标题 `Counter-Strike: Global Offensive`。加载了自编 `video.dll`（0.13 MB，FFmpeg 8.1）、重建的 `steamnetworkingsockets.dll`（0.12 MB）、FFmpeg 8.1 运行库、`client_panorama.dll`、`panorama.dll`、`matchmaking.dll`、`engine.dll` 等。
- **de_dust2**：同一测试副本带 `+map de_dust2` 启动，稳定运行超过 30 秒后人工结束。日志出现：

  ```text
  Connecting to public(loopback) ...
  map de_dust2
  Map: de_dust2
  ChangeGameUIState: CSGO_GAME_UI_STATE_LOADINGSCREEN -> CSGO_GAME_UI_STATE_INGAME
  ```

  出现 bot 名、热身倒计时和完整 HUD，表明已进入本地 loopback 服务器，不只是停在加载界面。
- 截图证据：
  - `work\client_de_dust2_20261215.png`：游戏窗口中的 `de_dust2`、武器、金钱、生命/护甲、弹药、雷达、热身倒计时和中文 HUD。
  - `work\client_mainmenu_20261215.png`：主菜单（Anubis 场景背景、左侧 CSGO 导航）已经加载；由于带 `-console`，开发控制台窗口覆盖在菜单上，控制台下方还能看到一个尚未点击的“Valve...”提示弹窗。

### 1.3 说明

- “稳定运行”只表示进程不再被上述致命问题结束，**不代表功能完整**。以下第 3 节仍列出大量运行时缺陷、贴图/音频缺失和未实现的 2023 行为。
- 本轮早期的两次完整 UI 初始化（`V8 Version` 重复、`NET_Init` 被调用多次）在替换为正确的 SNS/Audio 运行时模块后未再出现；当前主菜单和地图运行各有 1 次 `V8 Version` 初始化。此前重复初始化与旧 SNS shim 退回 null 之间的直接因果关系尚未单独证明。

## 二、启动阻断及处理

### 2.1 `panorama/code.pbin` 的 PAN02 签名校验

- 现象：x64 客户端在完成 engine/ClientDLL 启动后停在：

  ```text
  Resource panorama/code.pbin has invalid data.
  ```

- 根因：
  - x64 侧 `PanoramaResourceFileIntegrityCheck` 位于 `src\panorama\source2\panoramauiengine.cpp:177-231`，V2 分支要求 PAN02 头、512 字节签名、尾部 build/version 与 `GetEngineBuildNumber()` 一致，并用 V2 RSA 公钥验证签名；`wrap_resource.cpp:1218-1231` 在回调返回 false 时弹 Error。
  - 当前测试资源的官方 `code.pbin` 与官方 V2 签名不一致（本地三份副本内容相同，SHA256 为 `88621f42...7fdae`，尾部 build 为 13881；官方 x86 `panorama.dll` 本身已带跳过回调失败的补丁）。官方 x86 的 `PanoramaResourceFileIntegrityCheck` 会在校验前就写出 payload 指针/长度，因此其单字节报错分支补丁可继续加载；x64 2019 源实现则只在签名成功后写输出。
- 本轮处理：在测试运行副本 `bin\x64\panorama.dll` 的 RVA `0x17E68`（文件偏移 `0x17268`）把签名校验函数中 `test al,al; je error` 的短条件跳转 `74 0D` 改为 `90 90`，使校验失败后继续进入成功输出路径。备份：`bin\x64\panorama.dll.bak_prePbinSigBypass_20261215`。
- 状态/后续：这是兼容性二进制补丁，不是正式修复。需决定使用“未被前序 HUD 修改的官方 `code.pbin`”，或在 x64 源实现中增加受控的兼容路径；不应长期默默跳过签名。

### 2.2 NVAPI 编译桩在 NVIDIA 上触发致命错误

- 现象：主窗口建立后弹出错误框：

  ```text
  Failed to initialize NVAPI with error (0xFFFFFFFF), which is required when running on NVIDIA hardware. Your drivers may be corrupt or out of date.
  ```

- 根因：
  - 移植工程使用了自编 NVAPI 桩（`nvapi_stub.cpp`/`nvapi.lib`），在 NVIDIA 硬件上 `m_NVAPI_initStatus != NVAPI_OK`；`shaderapidx8.cpp:3229-3233` 对 NVIDIA 显卡将该状态视为致命错误。
  - x64 `shaderapidx9.dll` 中对应分支位于 RVA `0x219F5-0x21A23`：RVA `0x21A06` 的 `jne` 在 NVIDIA 且状态非零时跳到 Error 块。
- 本轮处理：测试运行副本 `bin\x64\shaderapidx9.dll` RVA `0x21A06`（文件偏移 `0x20E06`）`75 1B` → `EB 1B`，强制跳过 NVIDIA/NVAPI 致命块。备份：`bin\x64\shaderapidx9.dll.bak_preNvapiBypass_20261215`。
- 状态/后续：NVAPI 桩目前只覆盖让代码通过编译，真实 NVAPI 功能不可用；原版的“NVIDIA 驱动 AO/烟雾透视”安全修复也被绕过。完整移植需接入 64 位 NVAPI SDK（或明确记录该行为差异）。

### 2.3 `UIEventSet<const char*>` 对空字符串调用 `strdup`

- 现象：修复视频后，主菜单 UI 启动阶段出现无对话框的静默退出（正常运行为退出码 100）；调试器抓到主线程的访问违规并取得完整栈。
- 根因链（来自 `exception_watch.log`）：

  ```text
  client_panorama.dll+0x9D4731  strlen
  client_panorama.dll+0x2D6D67  strdup/MemAlloc_Alloc
  client_panorama.dll+0x7B3A21  panorama::UIEventSet<char const*> (src\panorama\uievent.cpp:68)
  client_panorama.dll+0x47BA0D  UIPopupButtonClicked::MakeEvent (ui_popup.h:19)
  client_panorama.dll+0x685A1A  CUI_Popup_Generic::SetDismissAndCancelEvent (ui_popup_generic.cpp:346)
  client_panorama.dll+0x685935  CUI_Popup_Generic::SetDisplayOk (ui_popup_generic.cpp:190)
  client_panorama.dll+0x40522E  CGameUI::CreateCommandMsgBoxForPopupManager (gameui_interface.cpp:1677)
  client_panorama.dll+0x4056B1  CGameUI::CreateMainMenuCommandMsgBox (gameui_interface.cpp:1730)
  client_panorama.dll+0x3BD875  ClientModeCSFullscreen::OnEvent (clientmode_csnormal.cpp:4438)
  matchmaking.dll+0x15298       event dispatcher
  engine.dll+...                Host_Init / 主循环
  ```

  - 以 `-insecure` 启动时，`Host_Init` 广播 `OnClientInsecureBlocked`；其处理器调用 `GameUI().CreateMainMenuCommandMsgBox(title, message, true)`，没有传入 `okCommand`/`closedCommand`，于是 `okCommand` 为 `NULL`。`SetDisplayOk` 把空事件串交给通用 popup，最终 `UIEventSet<const char*>` 无条件 `strdup(NULL)`。
- 本轮处理：在测试运行副本 `csgo\bin\x64\client_panorama.dll` 中，把 RVA `0x7B3A1C` 处对 `strdup` 的直接 `call` 改为 call 到代码空洞 RVA `0x9D3FB1` 的 13 字节桩：

  ```text
  test rcx, rcx
  jz  zero
  jmp strdup
  zero:
  xor eax, eax
  ret
  ```

  这样空串返回 0，`UIEventSet` 将空指针存入事件字段而不是崩溃。备份：`csgo\bin\x64\client_panorama.dll.bak_preUiEventNull_20261215`。
- 状态/后续：源文件 `src\panorama\uievent.cpp:66-69` 仍缺少空指针检查；目前是测试副本上的二进制补丁，必须回填源码并重建 `client_panorama.dll`/`panorama.dll`。

### 2.4 旧 `video.dll`（FFmpeg 4.x）导致的视频纹理复制崩溃

- 现象：修复 UIEventSet 后，调试器抓到另一个独立访问违规：`panorama.dll+0x22082D`（memmove）← `CopyMemory3D`（`wrap_texture.cpp:3084`）← `video.dll` 帧；随后视频线程调用 `NtTerminateProcess(...,1)`。普通运行对应退出码 100/1。
- 根因/证据：
  - 测试运行原本使用的 `game\bin\x64\video.dll` 为 4,610,448 字节，导出 `XMLParser_*`/RTMP/`VideoValidate` 等旧接口，导入 `libavcodec-58.dll`、`libavformat-58.dll`、`libavresample-4.dll`、`libavutil-56.dll`、`libswscale-5.dll`，并带自己的视频线程。
  - 仓库的 `tools\video_player\video_player.cpp` 是另一套 FFmpeg 8.1 的 `IVideoPlayer` 实现；`src\panorama\uiengine.cpp:6346` 在主线程调用 `VideoPlaybackRunFrame()`。快照中的预编译 `video.dll` 没有替换成该自编模块。
- 本轮处理：
  - 用 VS2022 按 `tools\video_player\video_player.cpp` 和 FFmpeg 8.1 导入库重建，产物 `work\videobuild\video.dll`（113,152 字节），部署到测试运行 `bin\x64\video.dll`。
  - 新模块导入 `avcodec-62.dll`/`avformat-62.dll`/`avutil-60.dll`/`swscale-9.dll`；测试运行动态库均存在。其导出覆盖引擎实际需要的 5 个入口（`CreateVideoPlayer`、`DeleteVideoPlayer`、`VideoPlaybackInitialize`、`VideoPlaybackRunFrame`、`VideoPlaybackShutdown`）。
  - 旧文件备份：`bin\x64\video.dll.bak_oldFfmpeg4_20261215`。
- 状态/后续：替换后视频线程崩溃消失，主菜单背景和 de_dust2 渲染正常启动；但自编播放器原文档已知的视频控件问题（非循环 WebM 重播、后退 15 秒）仍需验证/修复。该重建产物尚未回填快照。

### 2.5 `steamnetworkingsockets.dll` 旧空桩导致 `NET_Init` 空指针

- 现象：在上述修复后，主菜单和 `+map` 均在 UI/网络初始化阶段退出；调试器抓到主线程访问违规：

  ```text
  engine.dll+0x2B9DF5  NET_Init(bool)  (src\engine\net_ws.cpp:4453)
  engine.dll+0x27EAE9  _Host_RunFrame (host.cpp:4140)
  ...
  ```

  指令序列为 `call [SteamNetworkingSockets]` 后直接 `mov rcx,[rax]`；`rax=0`。
- 根因/证据：
  - 测试运行中的 `bin\x64\steamnetworkingsockets.dll` 是加载 `steamnetworkingsockets_real.dll` 的转发器；快照 `_stublib\sns\steamnetworkingsockets.dll` 的 `SteamNetworkingSockets` 导出实际是 `xor eax,eax; ret`，同样返回空。
  - 当前源码 `tools\sns_stub\steamnetworkingsockets_stub.cpp` 返回静态 no-op 接口对象（`SteamNetworkingSockets` 为 `lea rax,[rip+...]; ret`），SDR 初始化入口返回成功。`X64_PORT.md:38` 也说明该项目离线使用空桩、普通 IP 专服走 UDP。
  - `net_ws.cpp:4453-4454` 在 2019 源中无条件解引用 `SteamNetworkingSockets()`；本轮运行依赖正确的 no-op 接口对象来满足它。
- 本轮处理：
  - 用 VS2022 按当前 `tools\sns_stub\steamnetworkingsockets_stub.cpp` 重建，产物 `work\snsbuild\steamnetworkingsockets.dll`（105,472 字节，仅导入 `KERNEL32.dll`），部署到测试运行 `bin\x64\steamnetworkingsockets.dll`。
  - 备份：`bin\x64\steamnetworkingsockets.dll.bak_realShim_20261215`（原真实转发器）、`bin\x64\steamnetworkingsockets.dll.bak_emptyStub_20261215`（`_stublib` 旧空桩）。
  - 换用重建 stub 后，主菜单和 `+map de_dust2` 均不再在 NET_Init 退出，进程稳定；控制台中的 `Can't initialize steam datagram client.` 也不再出现，`SteamDatagramClient_Init succeeded` 仍保留。
- 状态/后续：SNS/SDR 是 no-op，在线 Steam 中继不可用，当前只支持本地/直连 UDP 路径。建议在 `engine/net_ws.cpp` 增加空指针防御作为额外加固；同时将重建的 SNS stub 纳入正式快照与部署。

### 2.6 `phonon.dll` 缺失/占位

- 现象：主菜单日志中 `Failed to init phonon: 1` 反复出现（一次 31 秒观察中 13,761 次，console.log 已达 2.17 MB）；同时有大量 `Failed to load sound '%music\halflife_alyx_01\mainmenu.mp3'`。
- 根因：
  - `tools\phonon_stub\phonon_stub.cpp` 的 12 个 `ipl*` 创建函数全部返回 `IPL_STUB_FAILURE = 1`，销毁/应用函数为空实现；这是正式 Steam Audio 2.x x64 集成前的占位，不是可工作的音频后端。
  - 引擎/声音系统会持续重试 phonon 初始化；主菜单音乐资源路径 `%music\halflife_alyx_01\mainmenu.mp3` 也加载失败。
- 本轮处理：按 `tools\phonon_stub\phonon_stub.cpp` 重建 `work\phononbuild\phonon.dll`（103,424 字节，12 个 `ipl*` 导出），部署到测试运行 `bin\x64\phonon.dll`。
- 状态/后续：日志中的 phonon/音乐重试仍然存在；需要真实的 Steam Audio x64 模块或更完善的占位实现，并核对主菜单音乐资源、`vaudio_miles.dll` 解码路径与声音搜索路径。此项未完成。

## 三、当前剩余问题

### 3.1 libpng 运行时 ABI 不匹配（已在报告 97 修复）

- **更新（2026-12-15，报告 97）**：根因是测试运行被补充 ZIP 覆盖为 libpng 1.6.43；恢复快照 `game\bin\x64` 自带的 1.5.2 后，主菜单与 `+map de_dust2` 的版本不匹配与 `Failed to convert image data to RGBA` 均为 0，见 [97_libpng152_runtime_restore.md](97_libpng152_runtime_restore.md)。
- 测试运行 `bin\x64` 中的 libpng 运行库报告 `1.6.43`，而模块按 `libpng-1.5.2` 头文件编译；日志反复出现：

  ```text
  PNG load error Application built with libpng-1.5.2 but running with 1.6.43
  Failed to convert image data to RGBA from materials/panorama/images/...
  ```

- 影响面包括 `map_icons/screenshots/1080p/default.png`、`overheadmaps/default.png`、`map_icons/screenshots/1080p/de_dust2.png`、多个 HUD 图标（`freezepanel`、`weaponpanel`、`deathnotice`、`teamcounter`、`healtharmor`）以及 `radialgradient.png` 等。地图仍可渲染，但图标/贴图会出现缺失或错误。
- 官方 x86 `console.log` 中未出现这些 `Application built with libpng-1.5.2...` / `Failed to convert image data to RGBA` 记录（其 PNG 告警为 `Interlace handling should be turned on...`，共 320 次）。需要匹配的 libpng 1.5.2 x64 运行库，或统一用 1.6.43 头文件重建受影响模块。

### 3.2 音频/音乐仍不可用

- 除 phonon 初始化失败外，主菜单音乐反复尝试加载 `%music\halflife_alyx_01\mainmenu.mp3` 并失败；部分地图/角色音效文件也缺失。需要检查 `vaudio_miles.dll` 的构建/部署和声音搜索路径、音乐资源是否在挂载的 VPK/目录中。

### 3.3 2023 matchmaking 行为缺失（源码已恢复，待重建，报告 98）

- **更新（2026-12-15，报告 98）**：已从 2023 `client.dll` 恢复 `UTIL_GenerateMMGameType` 的完整实现，候选源码通过 162 项 mock 单测、73 个 token/mask 与反编译逐项一致；尚未并回 x64 工程并重建，当前旧 stub 仍会产生 866 次告警。见 [98_matchmaking_gametype_source_recovery.md](98_matchmaking_gametype_source_recovery.md)。
- 启动时出现 866 次：

  ```text
  Cannot queue for match on unknown game mode: <casual|competitive|...>
  ```

- 来源是 2019 泄漏源码 `src\game\shared\cstrike15\cstrike15_matchmaking_utils.cpp:30-35` 的 `UTIL_GenerateMMGameType`，函数体被替换成只打印警告并返回 false。`+map` 本地 loopback 和 UDP 直连可运行，但在线 matchmaking/Play 队列行为尚不存在。
- 需从 2023 二进制还原/实现该函数相关行为，或为离线模式提供与正式版等价的 UI/队列路径，避免启动时 UI 反复尝试。

### 3.4 本地化、UI/API 与 2023 资产兼容

- 主菜单/进图日志中仍有大量 `Unable to localize`（例如 `#legacy_support_text_title`、`#legacy_support_text_desc`、`#link_to_steam_support`、`#matchdraft_phase_action_wait`、`#DemoPlayback_*`、`#Panorama_CSGO_Spray_Cursor_Hint` 等），以及 `Unknown command "cl_teamid_*"`、`Can't use cheat cvar cl_teamid_overhead_maxdist ...`、`Unknown command "sv_max_allowed_developer"`、`ConVarRef cl_embedded_stream_video_playing doesn't point to an existing ConVar`、`Invalid blend mode (0) using pan_dx`、缺失 VMT 等 2019 引擎/2023 资源与 UI 的兼容告警。
- `PutClientInServer: no info_player_start on level` 曾出现一次；地图/bot/玩家生成仍能完成，但应核对 2023 地图实体与玩家生成逻辑。
- 还需确认主菜单背景视频、Legacy 提示弹窗、`-insecure` 安全提示弹窗的实际交互与文本（当前主菜单截图被 dev console 覆盖，且弹窗尚未用键鼠确认）。

### 3.5 其他已知/结构性差异

- 官方环境中的 `code.pbin` 被前序修改（不再是官方未修改文件），而 `-insecure` 下 NVAPI 桩的安全修复被跳过；两者需要在正式方案中决定策略。
- `steamnetworkingsockets.dll`/`phonon.dll` 是离线占位；SDR/Steam 网络中继、Steam Audio 语音功能没有真实行为。
- 测试运行中的 `video.dll`、SNS stub、`phonon.dll` 是重建产物；快照 `game\bin\x64` 仍保留旧预编译文件。需要把重建流程纳入正式部署，避免再次把旧 `video.dll`/空桩装入测试或正式目录。

## 四、诊断工具、产物与运行注意

- **异常调试器**：`work\excwatch\excwatch.cpp`（功能：`DEBUG_ONLY_THIS_PROCESS`、首次机会/第二次机会异常栈、`NtTerminateProcess` 断点、`EXCWATCH_ARGS` 环境变量传游戏参数）。编译产物在 ASCII junction `D:\csgo_excwatch_dsh\excwatch.exe`；它通过 `CreateProcess` 返回的完整权限进程句柄修复了 DbgHelp 模块加载（调试事件句柄权限不足会导致 `SymLoadModuleExW` 返回错误 6）。
- **诊断脚本**：`scripts\run_with_watchers.ps1`、`window_watch.py`、`dbgwin_listener.py`、`capture_game_screen.ps1`、`symbolize_exc_stack.py`、`disasm_panorama_video_calls.py`、`compare_sns_stub.py`、`inspect_sns_shim.py` 等。
- **重建产物与来源**：
  - `work\videobuild\video.dll` ← `tools\video_player\video_player.cpp`（FFmpeg 8.1；VS2022 编译）
  - `work\snsbuild\steamnetworkingsockets.dll` ← `tools\sns_stub\steamnetworkingsockets_stub.cpp`
  - `work\phononbuild\phonon.dll` ← `tools\phonon_stub\phonon_stub.cpp`
  - 三者分别复制到 `work\x64test\bin\x64\`；旧文件备份如 2.4 – 2.6 节所列。
- **测试目录**：`work\x64test` / `D:\csgo_x64test_dsh`。游戏日志在工作区 `work\x64test\csgo\console.log`；异常调试日志 `work\x64test\exception_watch.log`；窗口/启动日志 `work\x64test\window_watch.log`、`launch_progress.log`。
- **DSH 沙箱注意**：普通 shell 是 Low 完整性且看不到 Medium 游戏进程；后台 job 可能继承 Low；测试时用 High 父令牌的 foreground 命令启动，并把测试游戏 exe 设成 Medium 标签。调试时需避免用 Low 进程本身启动游戏，否则会降低其完整性并可能产生无关失败。
- 官方安装和 `links\2023_port` 只读，本轮没有改动它们的文件。

## 五、下一步

1. 继续按 [BACKLOG.md](../BACKLOG.md) 的“客户端启动后续”C1–C6 执行：源码回填/干净重建、libpng ABI、phonon/音乐、matchmaking 行为、本地化/UI 兼容、主菜单交互回归。
2. 将测试运行中已验证的二级/运行时修复回填到快照源码并重建：至少包括 `UIEventSet<const char*>` 空指针保护、`video.dll` 的 FFmpeg 8.1 自编构建、SNS no-op stub、phonon stub；`code.pbin` 与 NVAPI 需制定正式策略。
3. 选定 `csgo_legacy` 作为主 x64 基线后，再继续把报告 95 的 V1–V5 等 2023→2019 行为差异回填到客户端/服务端源码，并建立干净构建与回归。
4. 目标未完成；不要把“能进主菜单/de_dust2”误认为 2023 行为已对齐。
