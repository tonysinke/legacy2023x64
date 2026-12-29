# 156 · V41 候选：剩余 server ConVar 批量注册（AI BT / Retake / 技术暂停 / versus）

- 日期：2026-12-15
- 关联：报告 141（缺失 cvar 清单）
- 状态：**已注册 23 个剩余 ConVar；白名单缺失警告从 36 降到 13。行为均未接线。**

## 一、本轮注册的 23 个 cvar

### 1. Guardian AI BT 难度（4 个）

`mp_guardian_ai_bt_difficulty_initial_value`（默认 `"2"`）、
`mp_guardian_ai_bt_difficulty_cap_beginning_round`（默认 `"2"`）、
`mp_guardian_ai_bt_difficulty_max_next_level_bots`（默认 `"3"`）、
`mp_guardian_ai_bt_difficulty_adjust_wave_interval`（默认 `"1"`）；
flags 均为 `FCVAR_REPLICATED | FCVAR_RELEASE`，帮助文本按 2023 原样。

### 2. Retake 模式 loadout（15 个）

- CT：`mp_retake_ct_loadout_default_pistol_round`、
  `mp_retake_ct_loadout_upgraded_pistol_round`、
  `mp_retake_ct_loadout_light_buy_round`、
  `mp_retake_ct_loadout_full_buy_round`、
  `mp_retake_ct_loadout_bonus_card`、
  `mp_retake_ct_loadout_bonus_card_availability`、
  `mp_retake_ct_loadout_enemy_card`。
- T：`mp_retake_t_loadout_default_pistol_round`、
  `mp_retake_t_loadout_upgraded_pistol_round`、
  `mp_retake_t_loadout_light_buy_round`、
  `mp_retake_t_loadout_full_buy_round`、
  `mp_retake_t_loadout_bonus_card`、
  `mp_retake_t_loadout_bonus_card_availability`、
  `mp_retake_t_loadout_enemy_card`。
- 公共：`mp_retake_max_consecutive_rounds_same_target_site`（默认 `"2"`）。

flags 均为 `FCVAR_REPLICATED | FCVAR_RELEASE`；默认值包含 2023 的
`#GameUI_Retake_Card_*` loadout 字符串，完整内容见补丁。

### 3. 技术暂停与 Bot/Versus（4 个）

| cvar | 默认 | flags | 帮助 |
| --- | --- | --- | --- |
| `mp_technical_timeout_duration_s` | `"0"` | `FCVAR_REPLICATED \| FCVAR_GAMEDLL \| FCVAR_RELEASE` | `How many seconds is a full technical timeout?` |
| `mp_technical_timeout_per_team` | `"0"` | `FCVAR_REPLICATED \| FCVAR_GAMEDLL \| FCVAR_RELEASE` | `How many technical timeouts are there per team?` |
| `mp_bot_ai_bt` | `""` | `FCVAR_GAMEDLL \| FCVAR_RELEASE` | `Use the specified behavior tree file to drive the bot behavior.` |
| `sv_versus_screen_scene_id` | `"0"` | `FCVAR_RELEASE` | `Determines which scene is used for the versus screen.` |

## 二、改动

修改 `shared\cstrike15\cs_gamerules.cpp`，在 V40 cvar 区域之后添加上述 23 个
`ConVar` 声明，默认值、flags、帮助文本从 2023 `server.dll` 静态初始化数据提取。

补丁：`work\src_backfill\v41_remaining_cvars.patch`

## 三、构建与验证

- v143 server 构建成功：`SERVER_EXIT=0`，0 个 error；`cs_gamerules.cpp` 重编。
- 新 `server.dll`：13,143,552 字节，SHA-256
  `08e3474407e33a12a2f4806f59940e4e1c913232f411a14e0f0180c43245596e`。
- 上一版 `server.dll`（`e3e2c7ad...`，13,136,896 字节）已备份为
  `csgo\bin\x64\server.dll.bak_preV41RemainingCvars_20261215`。
- DLL 字符串计数：23 个 cvar 名均旧=0 → 新≥1（`*_bonus_card` 因是
  `*_bonus_card_availability` 的子串而计数为 2）。
- 白名单缺失 cvar 警告：36 条 / 36 个唯一 → **13 条 / 13 个唯一**。
- 本地 `de_dust2` 40 秒进图存活；`Engine Error`=0、`Late precache`=0；
  `Failed to load models` 保持 2；`PrecacheScriptSound` 保持 3；无 csgo 崩溃事件。

## 四、剩余 13 个警告的类别

1. 9 个 `mp_guardian_*` 命令：
   `mp_guardian_add_bounds_pt`、`mp_guardian_add_enemy_spawn_pt`、
   `mp_guardian_add_player_spawn_pt`、`mp_guardian_bomb_plant_add_bounds_pt`、
   `mp_guardian_bomb_plant_new_bounds`、`mp_guardian_clear_all_bounds`、
   `mp_guardian_clear_all_enemy_spawns`、`mp_guardian_clear_all_player_spawns`、
   `mp_guardian_new_bounds`。
   这些在 2023 server 中是 ConCommand 注册（flags 侧值 `0x1097`，无 ConVar
   default/help），不能当作 cvar 注册。
2. 4 个未在 2023 server 字符串中找到的名字：
   `bot_coopmission_dz_engagement_limit`、`mp_coopmission_dz`、
   `sv_camera_fly_enabled`、`sv_disable_show_team_select_menu`。
   可能是客户端项或已移除。

## 五、边界

- 本轮为**注册阶段**，23 个 cvar 的行为均未接线：Guardian AI BT 难度调整、
  Retake loadout、技术暂停、bot behavior tree、versus screen 尚未实现。
- 剩余 13 个警告需要实现 9 个 Guardian 命令并确认 4 个客户端/已移除名称后，
  才能清零。
- 官方安装、VPK、`vmtcache.txt` 未改；无残留游戏进程。
- 目标“23版x64源码层补齐”仍未完成，保持 active。

## 六、产物

- `work\src_backfill\v41_remaining_cvars.patch`
- `work\src_backfill\cs_gamerules.cpp.origV41`
- `work\x64test\v41_remaining_cvars\server.dll`、`server.pdb`、`server_build.log`
- `work\x64test\v41_remaining_cvars\client_console_v41_local_20261215.log`
- `work\x64test\v41_remaining_cvars\v41_remaining_cvars_evidence.txt`
