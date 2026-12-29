# 111 · V3/V6/V9 server 集成到测试运行（全模块 x64 联动验证）

- 日期：2026-12-15
- 关联：报告 103（v143 server 构建）、报告 104（client_panorama 重建）、报告 105（V3 server 候选）、报告 109/110（panorama/shaderapidx9 源码化）
- 状态：**测试运行已从原版 `server.dll` 切换为 V3/V6/V9 源码构建的候选 `server.dll`（SHA `e22f1e02...`）。当前重建客户端 + engine + panorama + shaderapidx9 + vaudio_miles/celt + 新 server 的本地 `de_dust2` 与 `srcds_x64` 专用服务器冒烟均通过。V3 别名、V6 stomp_damage、V9 ApplyGameSettings 的新行为路径仍未实际触发验证。**

## 一、部署内容

- 服务器候选来自报告 105 的 v143 工程构建（后续 BOM 恢复后重建）：
  - 文件：`D:\csgo_fullbuild_dsh\src\game\server\Release_csgo\x64\server.dll`
  - 大小：13,125,632 字节；SHA-256
    `e22f1e02643aa048fcd2161c8ebeeda8cac4eff22f4ef7cc23d131949768e205`
  - 构建日志：`server_v143_build_v3.log`，59,952 字节。
- 源码包含：
  - 报告 105：V3 `HandleRadioAliasCommands`（`sorry`/`go_a`/`go_b`/`needrop`）；
  - 报告 100/103：V6 `stomp_damage`（仍为部分回填）和 V9 `sv_game_mode_flags` 命令注入；
  - 报告 98：`UTIL_GenerateMMGameType` 源文件并入（server 链接时因未引用被 `/OPT:REF` 移除，客户端已生效）。
- 测试运行原 server 备份为 `csgo\bin\x64\server.dll.bak_preV3Integrated_20261215`：
  - 13,087,232 字节，SHA-256 `9f6403f02d7dd794e1adac49e93160a428572ca42074102c6e998290bcc226b4`。

## 二、当前集成状态

测试运行当前主要模块：

| 模块 | SHA-256 前缀 | 来源/状态 |
|---|---|---|
| `server.dll` | `e22f1e02...` | 本工作副本 V3/V6/V9 v143 构建，本轮部署 |
| `client_panorama.dll` | `e26fa692...` | 报告 104 源码重建 |
| `engine.dll` | `06071e60...` | 报告 106 源码重建（phonon 一次性失败守卫） |
| `panorama.dll` | `8eae0d18...` | 报告 109 源码重建（已知修改版 pbin 兼容） |
| `shaderapidx9.dll` | `50294b8e...` | 报告 110 源码重建（NVAPI 初始化失败降级） |
| `vaudio_miles.dll` | `5436473e...` | 报告 107 FFmpeg x64 构建 |
| `vaudio_celt.dll` | `2863a03e...` | 报告 108 Source SDK x64 现成模块 |

`materialsystem.dll`、`engine_ds.dll`、`panorama_text_pango.dll`、`panoramauiclient.dll` 等仍为快照自带的 x64 构建；`phonon.dll` 仍为无功能桩，`nvapi` 仍为桩；`steamnetworkingsockets.dll` 仍为 no-op 接口对象。

## 三、实机验证

### 3.1 本地客户端 `de_dust2`（40 秒）

- 参数：`-console -condebug -insecure -novid -worldwide -d3d9ex -windowed -noborder -w 1280 -h 720 +map de_dust2`。
- 进程存活（pid 14480），CPU 约 112.5 秒，工作集约 2.51 GB；运行中模块列表确认：
  - `server.dll` 来自 `csgo\bin\x64`，加载的是新 V3 构建；
  - `client_panorama.dll`、`engine.dll`、`panorama.dll`、`shaderapidx9.dll`、`vaudio_miles.dll`、`vaudio_celt.dll` 均为当前重建版本。
- 日志：43,198 字节/802 行；`Host_NewGame` 2、`de_dust2` 8、`Engine Error` 0、`Failed to load sound` 0、`Unable to load voice codec` 0、`Failed to init phonon` 1、`Unable to localize` 36。
- 运行结束后无残留游戏进程。

### 3.2 专用服务器 `srcds_x64` 冒烟（20 秒）

- 启动 `srcds_x64.exe -console -game csgo -insecure -usercon +sv_lan 1 +map de_dust2`，使用测试运行中同一个新 `server.dll`。
- 20 秒时进程存活；stdout 20,602 字节，SHA-256
  `8bb0c435a46c30a73d47bd07d2105a1d21ad4a0b03ebdfcccd1bcb01e5dd89f9`，与原始 server 基线和报告 105 的 V3 smoke 逐字节一致；`Host_NewGame` 2。
- 窗口标题 `Engine Error`（既有 `CTextConsoleWin32::GetLine` 控制台输入提示）；已停止进程，无残留。

## 四、边界与下一步

- 测试运行现在集成了源码重建的 server、client_panorama、engine、panorama、shaderapidx9 和音频模块；原始 server 备份仍保留。
- V3 的 `sorry`/`go_a`/`go_b`/`needrop` 命令尚需由真实玩家控制台输入触发；V6 的 `stomp_damage`（且 V6 数值型 attacker 回退仍未对齐）与 V9 的 `game/gamemodeflags` 下调也未做行为级验证。
- 本地化警告（主菜单 14、进图 36）与商店 VGUI 材质/贴纸材质/BotProfile `Rank`/粒子序列等资产兼容警告仍存在；未在本轮处理。
- 真实 x64 Steam Audio/phonon、真实 NVAPI SDK、x64 `vaudio_speex`、实际麦克风/联机语音传输、`engine_ds.dll` 重建、其余非核心模块及 V1/V2/V4/V5、V7/V8/V10 等源码回填仍未完成。
- 目标“23版x64全面补齐”尚未达到，继续保持 active。

## 五、产物

- `work\src_backfill\deploy_round11_server_v3.csv`
- `work\x64test\serverbuild\server_v3_integrated.dll`、`server_v3_integrated.pdb`
- `work\x64test\serverbuild\server_v143_build_v3.log`
- `work\x64test\serverbuild\console_server_v3_integrated_dedust2_20261215.log`
- `work\x64test\serverbuild\srcds_v3_integrated_stdout.log`
- `work\x64test\serverbuild\serverbuild_evidence.csv`
- 测试运行备份：`D:\csgo_x64test_dsh\csgo\bin\x64\server.dll.bak_preV3Integrated_20261215`
