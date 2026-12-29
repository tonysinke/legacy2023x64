# 236 · V115：盾/弹跳雷/Retake 等剩余 cvar 注册与盾速度逻辑

- 日期：2026-12-16
- 关联：报告 235（V114）
- 状态：**补注册 23 个 2023 剩余游戏侧 cvar（盾、弹跳雷、Retake、Guardian、ping/radio 等），并接入 `mp_shield_speed_deployed/holstered` 到玩家最大速度计算；大量盾/弹跳雷行为仍缺失。**

## 改动

`cs_gamerules.cpp` 新增（按 2023 cvar 初始化表默认值/flags/help）：

- 弹跳雷/弹药：`ammo_grenade_limit_bumpmine`、`sv_bumpmine_arm_delay`、`sv_bumpmine_detonate_delay`；
- 盾：`mp_shield_speed_deployed`、`mp_shield_speed_holstered`、`sv_shield_purchase_restricted_to`、
  `sv_shield_explosive_damage_*`（scale/mult/cap/mindist/crouch_bonus）、`sv_shield_hitpoints`、
  `sv_shield_bash_damage_to_players`、`sv_shield_bash_damage_to_nonplayer`；
- Retake：`mp_retake_t_count`、`mp_retake_ct_count`；
- 其他：`mp_guardian_draw_bounds`、`sv_fade_player_visibility_farz`、`player_ping_token_cooldown`、
  `sv_radio_throttle_window`、`sv_playerradio_use_allowlist`、`sv_mute_players_with_social_penalties`、
  `sv_mapvetopickvote_phase_duration`、`sv_prime_accounts_only`、`sv_invites_only_mainmenu`。

`cs_player_shared.cpp`：`CCSPlayer::GetPlayerMaxSpeed` 在 `HasShield()` 时根据盾是否展开，用
`mp_shield_speed_deployed` / `mp_shield_speed_holstered` 限制最大速度；原 `CS_PLAYER_SPEED_SHIELD` 常量被替换。

补丁：`work\src_backfill\v115_v4_shield_grenade_cvars.patch`。

## 验证

- v143 server/client_panorama 构建均 `MSBUILD_EXIT=0`。
- 新 `server.dll`：13,194,240 字节，SHA-256
  `764b8bad0f5a4efdffaf0e07f7d045ead5c921eb7db126488641463be6a07796`；
- 新 `client_panorama.dll`：24,860,672 字节，SHA-256
  `6bcfc7ebbcc176e4cdde1fe03f5b80fcbd0a1a5c654d752499d92c7a271398c6`。
- 专用服务器 RCON `find` 已确认盾 hitpoints=850、盾速度 170/200、弹跳雷延迟 0.3/0.25、
  Retake T/CT 数量 3/4 等 cvar 注册与默认值。

## 边界

- 盾整体仍处于 `CS_SHIELD_ENABLED` 关闭状态，`HasShield()` 当前恒为 false；
- 盾耐久/爆炸/盾击、弹跳雷延迟、Retake 数量等 cvar 仅注册，尚未接入实际武器/模式逻辑；
- 未做盾速度或上述行为的运行时验证。
