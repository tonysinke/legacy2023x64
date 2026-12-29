# 226 · V105：Danger Zone 重生系统 cvar 注册

- 日期：2026-12-16
- 关联：报告 221（V100）、2023 cvar CSV 证据
- 状态：**注册 7 个 2023 Danger Zone 重生 cvar（名称/默认值/可确认 flags/帮助文本）；重生队列与复活行为仍未实现。**

## 改动

`cs_gamerules_survival.cpp` `#ifdef GAME_DLL` cvar 区新增：

- `sv_dz_enable_respawn = 1`（`FCVAR_RELEASE | FCVAR_REPLICATED`）
- `sv_dz_enable_respawn_solos = 0`（`FCVAR_RELEASE | FCVAR_REPLICATED`）
- `sv_dz_respawn_wait_time_per_death = 10`
- `sv_dz_respawn_additional_wait_time_solo = 15`
- `sv_dz_respawn_pick_time = 10`
- `sv_dz_last_respawn_wave = 3`（help: “Missile wave number to prevent respawns, >5 will allow respawns on all waves”）
- `sv_dz_last_respawn_warning = 15`

依据：2023 `server.dll` cvar 初始化表（`links/2023_reverse/output/...cvar初始化函数全表...csv`）。

补丁：`work\src_backfill\v105_v4_respawn_cvars.patch`。

## 验证

- v143 server/client_panorama 构建均 `MSBUILD_EXIT=0`。
- 新 `server.dll`：13,185,536 字节，SHA-256
  `fd21274376aeac5f8e45f42a5f361d742c9da2a693ddb9b3c552a376421945d8`；
- 新 `client_panorama.dll`：24,854,528 字节，SHA-256
  `d81d121ba9f510e0ac32d8f66b0a214ec75c026ae850bc84e101113715f81a3d`。
- 专用服务器 RCON `find sv_dz_enable_respawn` 显示
  `sv_dz_enable_respawn = "1"` 与 `sv_dz_enable_respawn_solos = "0"`（game replicated）；
  其余 cvar 已编译注册（`find` 仅显示被复制的两项）。

## 边界

- 仅注册 cvar；`CSurvivalGameRules::OnPlayerKilled` 入队、`0x10566790` 队列处理、
  复活事件与 `UI.ArmsRace.Kill3`/`Demoted` 仍未实现。
