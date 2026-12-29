# 227 · V106：带伞时缩短 spawn rappel 最短取消时间

- 日期：2026-12-16
- 关联：报告 226（V105）
- 状态：**按 2023 cvar 与消费函数加入 `sv_spawn_rappel_min_duration_with_chute`，在有伞/展开伞时使用 2.5 秒最短爬绳时间；传统无伞使用 8.0 秒。**

## 依据

- 2023 cvar 表：`sv_spawn_rappel_min_duration_with_chute` 默认 `2.5`、flags `0x82000`（RELEASE|REPLICATED）；
- 2023 消费函数 `0x10498ED0` 在 `m_nParachuteState < 2` 时读取 `sv_spawn_rappel_min_duration`，否则读取带伞 cvar，并与生存开始时间比较；
- `PLAYER_PARACHUTE_NOT_YET_DEPLOYED` 枚举值为 2，对应 `m_nParachuteState < 2` 为无伞/已落地。

## 改动

`cs_player_shared.cpp`：

- 新增 `ConVar sv_spawn_rappel_min_duration_with_chute( "sv_spawn_rappel_min_duration_with_chute", "2.5", FCVAR_REPLICATED | FCVAR_RELEASE, "" );`
- `CCSPlayer::AttemptToStopSpawnRappelling` 根据 `m_nParachuteState` 选择 8.0 或 2.5 秒最短取消时间。

补丁：`work\src_backfill\v106_v4_rappel_chute_duration.patch`。

## 验证

- v143 server 构建 `MSBUILD_EXIT=0`；client 未改，保持 V105。
- 新 `server.dll`：13,186,048 字节，SHA-256
  `be195a139a0ead25dfed9959830a393ebb284eebffea98b0dbfb8dee9035d334`；
- 专用服务器 RCON `find sv_spawn_rappel_min_duration` 显示
  `sv_spawn_rappel_min_duration = "8.0"` 与
  `sv_spawn_rappel_min_duration_with_chute = "2.5"`（均 game replicated）。

## 边界

- 未在 Danger Zone 中做实际爬绳取消与带伞状态切换的运行时验证。
