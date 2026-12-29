# 244 · V123：V8 生存重生队列初版

- 日期：2026-12-16
- 关联：报告 243（V122）
- 状态：**新增 `CSurvivalGameRules` 重生队列；`OnPlayerKilled` 入队，`OnEachTickThink` 到期调用 `RoundRespawn`。**

## 依据与改动

- 2023 `CSurvivalGameRules+0x7E0` 是 16 字节元素的再生队列；
- 2023 入队函数用 `(死亡次数+1) * sv_dz_respawn_wait_time_per_death`，单排再加
  `sv_dz_respawn_additional_wait_time_solo`；
- `cs_gamerules_survival.h` 增加 `RespawnQueueEntry_t`、队列及 `AddToRespawnQueue`/`ProcessRespawnQueue`；
- `OnPlayerKilled` 末尾调用入队；`OnEachTickThink` 在 `UpdateSpawnStage()` 后处理队列；
- 目前仅支持 `sv_dz_enable_respawn`，单排需 `sv_dz_enable_respawn_solos`，warmup 不入队。

补丁：`work\src_backfill\v123_v8_respawn_queue.patch`。

## 验证

- v143 server/client_panorama 构建均 `MSBUILD_EXIT=0`。
- 新 `server.dll`：13,198,848 字节，SHA-256
  `f7e3200e9bb7a2533bd3d4bde10ba7419deb92cdc7ab236fb3bd59d3dc0b4408`；
- 新 `client_panorama.dll`：24,862,208 字节，SHA-256
  `3ac57cf3d8955594fcba26e33e6cb4726346ab5a768cea36da524d0acdefe538`。
- 专用服务器 `dz_blacksite` 启动并通过 RCON `status` 与 `find sv_dz_enable_respawn`。

## 边界

- 未实现 2023 的波次限制（`sv_dz_last_respawn_wave`）、倒计时/警告事件（`show_survival_respawn_status`、
  `sv_dz_last_respawn_warning`、`sv_dz_respawn_pick_time`）及完整状态机；
- 未做“死亡→等待→实际复活”运行时验证。
