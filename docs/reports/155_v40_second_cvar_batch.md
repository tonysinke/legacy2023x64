# 155 · V40 候选：第二批 cvar 注册（HUD/声音/人质/Guardian UI）

- 日期：2026-12-15
- 关联：报告 141（缺失 cvar 清单）
- 状态：**已注册 6 个 cvar；本轮仅注册声明，未接线行为。**

## 一、候选与证据

2023 初始化元数据：

| cvar | 默认 | flags | 帮助文本 |
| --- | --- | --- | --- |
| `sv_hide_roundtime_until_seconds` | `"0"` | `FCVAR_REPLICATED \| FCVAR_RELEASE` | 无 |
| `bot_max_hearing_distance_override` | `"-1"` | `FCVAR_REPLICATED \| FCVAR_RELEASE` | `Max distance bots can hear targets.` |
| `mp_hostages_spawn_force_positions_xyz` | `""` | `FCVAR_REPLICATED \| FCVAR_RELEASE` | `Comma separated list of xyz locations to force spawn positions, e.g. 'x1 y1 z1,x2 y2 z2'` |
| `mp_guardian_loc_string_hud` | `"#guardian_mission_type_kills"` | `FCVAR_REPLICATED \| FCVAR_RELEASE` | `Loc string token to use on hud for this mission, otherwise default to kills with weapon.` |
| `mp_guardian_loc_string_desc` | `""` | `FCVAR_REPLICATED \| FCVAR_RELEASE` | `Loc string token for instructions for this mission, otherwise default to kills with weapon.` |
| `mp_guardian_bomb_plant_custom_x_mark_location` | `""` | `FCVAR_REPLICATED \| FCVAR_RELEASE` | `x,y,z to display an X for the bomb plant in guardian missions with custom bomb plant boundaries.` |

- 2023 `server.dll` 中这些 cvar 对象只查到初始化/析构引用，未发现直接的游戏逻辑引用。
- 当前 2019 源码没有对应声明；本轮只补声明，未接线 HUD 隐藏、bot 听觉覆盖、人质
  xyz 出生位置、Guardian 任务本地化/炸弹点位标记等行为。
- `bot_max_hearing_distance_override` 在 `bspconvar_whitelist.txt` 中出现两次。

## 二、改动

修改 `shared\cstrike15\cs_gamerules.cpp`，在 Guardian cvar 区域附近添加六个
`ConVar`，使用上表精确默认值、flags 和帮助文本。

补丁：`work\src_backfill\v40_second_cvar_batch.patch`

## 三、构建与验证

- v143 server 构建成功：`SERVER_EXIT=0`，0 个 error；`cs_gamerules.cpp` 重编。
- 新 `server.dll`：13,136,896 字节，SHA-256
  `e3e2c7ad9083b5f4a4769aafa3fb01dac79054b476ace0ed2a074712e40999f0`。
- 上一版 `server.dll`（`397b5a3a...`，13,135,360 字节）已备份为
  `csgo\bin\x64\server.dll.bak_preV40SecondCvarBatch_20261215`。
- DLL 字符串计数：六个 cvar 名和各帮助文本均旧=0 → 新=1。
- 白名单缺失 cvar 警告：43 条 / 42 个唯一 → **36 条 / 36 个唯一**
  （`bot_max_hearing_distance_override` 重复，因此总数减少 7、唯一数减少 6）。
- 本地 `de_dust2` 40 秒进图存活；`Engine Error`=0、`Late precache`=0；
  `Failed to load models` 保持 2；`PrecacheScriptSound` 保持 3；无 csgo 崩溃事件。

## 四、边界

- 本轮为**注册阶段**，六个 cvar 的行为均未接线。
- `sv_hide_roundtime_until_seconds` 预计在客户端 HUD 使用；
  `mp_hostages_spawn_force_positions_xyz`、Guardian loc/炸弹标记可能位于客户端或
  尚未实现的模式路径。
- 官方安装、VPK、`vmtcache.txt` 未改；无残留游戏进程。
- 目标“23版x64源码层补齐”仍未完成，保持 active。

## 五、产物

- `work\src_backfill\v40_second_cvar_batch.patch`
- `work\src_backfill\cs_gamerules.cpp.origV40`
- `work\x64test\v40_second_cvar_batch\server.dll`、`server.pdb`、`server_build.log`
- `work\x64test\v40_second_cvar_batch\client_console_v40_local_20261215.log`
- `work\x64test\v40_second_cvar_batch\v40_second_cvar_batch_evidence.txt`
