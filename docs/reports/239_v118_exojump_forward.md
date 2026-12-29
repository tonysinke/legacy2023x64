# 239 · V118：`sv_exojump_jumpbonus_forward` 接入

- 日期：2026-12-16
- 关联：报告 238（V117）
- 状态：**`AirAccelerate` 在 ExoJump 且非蹲伏 + `m_duckUntilOnGround` 状态时，将空中 wishspeed 乘以 `1 + sv_exojump_jumpbonus_forward * 1.5`。**

## 依据与改动

- 2023 `sv_exojump_jumpbonus_forward` 默认 0.4，help “ExoJump forwards velocity bonus when duck jumping”；
- 2023 反编译的空中加速路径在满足条件时取基础系数 `1.5`，再用 cvar 乘以该系数叠加到上限；
- `gamemovement.cpp` 的 `AirAccelerate` 在标准 `sv_air_max_wishspeed` 限制后，
  对 `HasExoJump() && !m_Local.m_bDucking && m_duckUntilOnGround` 提高 wishspeed；
- 新增 `extern ConVar sv_exojump_jumpbonus_forward;`。

补丁：`work\src_backfill\v118_v4_exojump_forward.patch`。

## 验证

- v143 server/client_panorama 构建均 `MSBUILD_EXIT=0`。
- 新 `server.dll`：13,196,800 字节，SHA-256
  `5f6221e2109256a7370e79dce1730e8c5cec57ba621ff769f47de2f4b77aa42b`；
- 新 `client_panorama.dll`：24,862,208 字节，SHA-256
  `f103b05e765d931ac2a49dce29b924745eebc3df387e982f1530b292690ee3ad`。

## 边界

- 未做 ExoJump 蹲跳的运行时速度验证；
- 条件映射（非蹲伏 + `m_duckUntilOnGround`）按 2023 反编译的字段形态重建，未逐字节对齐完整空中加速公式。
