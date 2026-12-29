# 126 · V2 `CCSPlayer::Precache` 2023 源码回填

- 日期：2026-12-15
- 关联：报告 95、99（V2 差异确认）；报告 103、111（server v143 构建/部署路线）
- 状态：**V2 已回填并通过 v143 构建与运行时验证。** 当前函数内唯一引号字符串由 61 增至 107，与 2023 V2 的 107 个完全一致；46 个新增字符串全部存在于 `server.dll`。`sv_holiday_mode` 分支经服务器 `listmodels` 验证互斥加载。

## 一、差异映射

- 2023 官方 `server.dll`：`CCSPlayer::Precache`，VA `0x1045c7b0`，函数大小 4126 字节；反编译 `work\decomp_candidates.txt` 第 1–688 行。
- 当前源码：`src\game\server\cstrike15\cs_player.cpp` 的 `CCSPlayer::Precache`（原约 1127 行起）。
- 当前实现与 2023 的前半部分已一致，未改动：
  - `PlayerModelInfo` 玩家模型循环及 `GetPlayerViewmodelArmConfigForPlayerModel` 的 3 个 glove/sleeve 模型预缓存；
  - 非 Survival 时的自定义角色定义循环（2023 条件为 `game_type==6 && game_mode==0` 时跳过，当前 `IsPlayingSurvival()` 定义正是该组合）；
  - 2023 的 `sv_holiday_mode` ConVar 在当前 2019 源码已存在，值为 `0=OFF, 1=Halloween, 2=Winter`，无需新增。
- 新增 46 个字符串，按类型：
  - **22 个 TDM 里程碑音效**：`Felix.TDM_et_*` 7 个、`Felix.TDM_nu_*` 8 个、`Felix.TDM_pt_*` 7 个。
  - **7 个 ghost 音效**：`SprayCan.ShakeGhost`、`SprayCan.PaintGhost`、`Player.GhostKnifeSwish`、`Player.GhostKnifeHit`、`Player.GhostTaserShoot`、`Player.BecomeGhost`、`Player.GhostIdle`。
  - **4 个 UI/Survival 音效**：`UI.PlayerPing`、`Survival.LongJumpAbility`、`Survival.JumpAbility`、`Survival.BumpMinePickUp`。
  - **6 个粒子**：`player_ping`、`ghost_screenglow`、`ghost_player_whisps`、`snow_hit_player_screeneffect`、`zone_motes`、`achieved`。
  - **7 个模型**：`models/ghost/ghost.mdl`、`models/player/zombie_ghost.mdl`、`models/props/cs_office/Snowman_body.mdl`、`models/props_survival/parachute/chute.mdl`、`models/weapons/v_parachute.mdl`、`models/player/custom_player/legacy/tm_phoenix_heavy.mdl`、`models/player/custom_player/legacy/ctm_heavy.mdl`。

## 二、源码改动

修改文件：`src\game\server\cstrike15\cs_player.cpp`

1. 音效：在原有声音列表中加入 TDM、`UI.PlayerPing` 与 Survival 能力音效。
2. 粒子：在 `speech_voice` 后加入 `player_ping`。
3. 重型模型：配合 `CSGameType_Cooperative`（`IsPlayingCooperativeGametype()`）同时预缓存 `tm_phoenix_heavy.mdl` 与 `ctm_heavy.mdl`；2019 源码此前只缓存 `g_pszHeavyPhoenixModel`，且带 `IsModelPrecached` 检查。
4. 节日分支：
   - `sv_holiday_mode == 1`：加入 ghost 粒子/音效/模型，并用 `GetPlayerViewmodelArmConfigForPlayerModel("models/player/zombie_ghost.mdl")` 查找并预缓存其 glove/sleeve 三个模型；该 helper 在无匹配时回退表首项，与 2023 的静态表搜索/回退行为一致。
   - `sv_holiday_mode == 2`：加入 `snow_hit_player_screeneffect` 与 `Snowman_body.mdl`。
5. Survival/伞具：将 `chute.mdl`、`v_parachute.mdl`、`Survival.DropzonePullRipcord`、`Survival.ParachuteDeploy` 移出 Survival 条件（与 2023 无条件预缓存一致）；Survival 条件块只保留 `Survival.CreepDamage`、`HealthShot.Pickup`、`danger_in_zone`，并加入 `zone_motes`。
6. 在 `BaseClass::Precache()` 前加入无条件 `achieved` 粒子。

补丁与备份：

- 补丁：`work\src_backfill\cs_player_precache_v2.patch`
- 原文件：`work\src_backfill\cs_player_precache.cpp.orig`
- 工作副本身份备份：`src\game\server\cstrike15\cs_player.cpp.preV2Precache`

## 三、构建

- 命令：`server_win64.vcxproj` / `Configuration=Release` / `Platform=x64` / `v143` / SDK `10.0.19041.0`，禁用 PreBuild/PostBuild/PreLink 事件，`BuildProjectReferences=false`。
- 结果：`SERVER_EXIT=0`；构建日志确认重编 `cs_player.cpp`，0 个 error；仅有既有 C4819 代码页 warning。
- 产物：`server.dll` 13,127,680 字节，SHA-256
  `6d241ff17d4c916942a0c8865ae17e42e6f551a984e9d73caf7fc9d22da42eef`。
- 原测试运行 `server.dll`（`6b510e37...`）已备份为
  `csgo\bin\x64\server.dll.bak_preV2Precache_20261215`。

## 四、验证

### 4.1 字符串与构建产物

- 46/46 新增字符串在构建出的 `server.dll` 中存在。
- 函数内唯一引号字符串：改前 61，改后 107，2023 V2 反编译侧为 107。

### 4.2 本地进图

使用 `csgo_win64.exe` 本地监听服务器，每次 40 秒：

- 普通 `+map de_dust2`：存活，`Host_NewGame`=2，无崩溃事件。
- `+sv_holiday_mode 1 +map de_dust2`：存活，无崩溃事件。
- `+sv_holiday_mode 2 +map de_dust2`：存活，无崩溃事件。
- 三份日志均只有与修复前相同的 4 个既有资源失败（`globe.svg`、`gamemodes_server.txt`、`Snowball.Bounce`、`balkan_epic_blank`）；没有本次新增模型/音效的缺失告警。

### 4.3 专用服务器 `sv_holiday_mode` 分支配对

使用 `srcds_x64.exe` 真实控制台、`game_type=0`、`game_mode=0`、`sv_holiday_mode` 分别为 0/1/2，查询 RCON `listmodels`：

| sv_holiday_mode | ghost/zombie_ghost | Snowman_body | 重甲 tm/ctm |
|---:|---|---|---|
| 0 | 无 | 无 | 有（另有来源，见下） |
| 1 | `ghost.mdl`、`zombie_ghost.mdl` 有 | 无 | 有 |
| 2 | 无 | 有 | 有 |

- 模式 1 的模型在客户端连接前即已加载，说明 `CCSPlayer::Precache` 在地图加载阶段执行，且 `sv_holiday_mode` 分支按值生效。
- 模式 0/2 不加载 ghost 模型，模式 1/2 分别只加载 ghost/Snowman，三者互斥，符合 2023 控制流。
- 模式 0 也出现两种 heavy 模型，说明它们在当前数据/其他源码路径中已被预缓存；因此该测试不能单独证明新增 heavy 分支执行，但源码条件、字符串与 2023 反编译一致。
- RCON 回显确认 `sv_holiday_mode` 分别为 `1`、`2`；`game_type=0`、`game_mode=0`。
- 模式 1 服务器上另成功连接了一个客户端，`status` 显示 `1 humans ... spawning`，无崩溃。

## 五、边界与下一步

- V2 已完成；V1（GC shared-object 类注册）、V4（LoadRoundDataInformation schema）、V5（ScorePlayerKill TDM 事件）仍未回填。
- V6 已回填 `stomp_damage`/`inair`，但数值型 attacker 回退仍需要补 `CTakeDamageInfo` 新字段及其生产方；V7/V8/V10 仍未回填。
- TDM/UI/Survival 新音效目前只验证了预缓存调用和编译产物，没有在实际对局中触发播放。
- 官方安装、VPK、原始源码树未改；测试运行仅替换了 `server.dll`，官方 `vmtcache.txt` 哈希保持 `289099...`。
- 目标“23版x64源码层补齐”仍未完成，保持 active。

## 六、产物

- `work\src_backfill\cs_player_precache_v2.patch`、`cs_player_precache.cpp.orig`
- `work\x64test\v2_precache\server.dll`、`server.pdb`、`server_build.log`
- `work\x64test\v2_precache\v2_precache_evidence.txt`
- `work\x64test\v2_precache\listmodels_mode1_before_client.txt`、`listmodels_mode1_after_client.txt`、`listmodels_mode0.txt`、`listmodels_mode2.txt`
- `work\x64test\v2_precache\client_console_normal_20261215.log`、`client_console_holiday1_20261215.log`、`client_console_holiday2_20261215.log`、`client_console_dedicated_mode1_20261215.log`
