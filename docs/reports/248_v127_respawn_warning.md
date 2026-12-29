# 248 · V127：重生倒计时警告事件

- 日期：2026-12-16
- 关联：报告 247（V126）
- 状态：**`ProcessRespawnQueue` 在剩余时间进入 `sv_dz_last_respawn_warning` 窗口时发送警告倒计时事件。**

## 依据与改动

- `sv_dz_last_respawn_warning`（默认 15）此前只注册未使用；
- `ProcessRespawnQueue` 对未警告且仍死亡的条目计算 `m_flRespawnTime - curtime`；
- 剩余时间在 `(0, sv_dz_last_respawn_warning]` 时设置 `m_bWarning`，并发送
  `show_survival_respawn_status`（`#Survival_Respawn_Countdown`、`userid`、剩余 `duration`）。

补丁：`work\src_backfill\v127_v8_respawn_warning.patch`。

## 验证

- v143 server/client_panorama 构建均 `MSBUILD_EXIT=0`。
- 新 `server.dll`：13,199,872 字节，SHA-256
  `8ebda6dbc450f789820498df6a86161faab19998b32213844c8ac467d99be18e`；
- 新 `client_panorama.dll`：24,862,720 字节，SHA-256
  `bd4ba12a187eb461883cd414ea26eb11e5d56109136f1da124d1aa4cab5cde35`。
- 最终 cvar 覆盖审计：2023 server.dll 初始化表中仅 `cl_use_simd_bones`、`panel_test_title_safe`
  不在游戏源码字符串中，二者已确认由链接库提供。

## 边界

- 警告事件的 token 采用现有 `#Survival_Respawn_Countdown`，未确认真实 2023 warning 文案；
- 未实现 `sv_dz_respawn_pick_time` 和完整重生状态机；
- 未做实际死亡/倒计时/复活运行时验证。
