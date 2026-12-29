# 245 · V124：重生队列波次门控与倒计时事件

- 日期：2026-12-16
- 关联：报告 244（V123）
- 状态：**入队时按 `sv_dz_last_respawn_wave` 与当前 Danger Zone 波次门控，并发送 `show_survival_respawn_status` 倒计时事件。**

## 依据与改动

- 2023 入队函数会发送 `show_survival_respawn_status`，`loc_token = "#Survival_Respawn_Countdown"`，
  字段 `userid`/`duration`；
- `sv_dz_last_respawn_wave` help：“Missile wave number to prevent respawns, >5 will allow respawns on all waves”；
- `cs_gamerules_survival.cpp` 的 `AddToRespawnQueue`：
  - 读取 `GetNextBombWaveIndex()`，当 `last_wave <= 5` 且当前波次 >= last_wave 时不再入队；
  - 入队后创建并发送 `show_survival_respawn_status`，duration 为计算出的等待秒数。

补丁：`work\src_backfill\v124_v8_respawn_status.patch`。

## 验证

- v143 server/client_panorama 构建均 `MSBUILD_EXIT=0`。
- 新 `server.dll`：13,198,848 字节，SHA-256
  `7994eac0f0a877c74d0f6ef9790f9f82ac270593c8a661718aaeaba415beda0c`；
- 新 `client_panorama.dll`：24,862,208 字节，SHA-256
  `7343bc7c9e891452bbbc4bcb89a27c90da45acfa13068d414cbc9f7d209ce37f`。

## 边界

- 波次索引语义（`>= last_wave`）按 cvar name/help 近似，未与 2023 逐字节核对；
- 未实现 `sv_dz_last_respawn_warning`、`sv_dz_respawn_pick_time` 和“冷却过长”提示；
- 未做实际死亡/倒计时/复活运行时验证。
