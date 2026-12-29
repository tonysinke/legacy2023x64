# 233 · V112：`mp_consecutive_loss_aversion`

- 日期：2026-12-16
- 关联：报告 232（V111）
- 状态：**新增 `mp_consecutive_loss_aversion`（默认 1，RELEASE|REPLICATED）；回合胜利时胜方连续败场计数按 1 递减并下限 0，而不是直接清零。**

## 依据与改动

- 2023 cvar 表：`mp_consecutive_loss_aversion` 默认 `1`、flags `0x82000`（RELEASE|REPLICATED）；
- 2023 消费函数在胜利分支读取该 cvar 后，将连续败场计数减 1 并 clamp 到 0；
- `cs_gamerules.cpp` 新增该 cvar，并在 `WINNER_TER`/`WINNER_CT` 两个分支把胜方
  `m_iNumConsecutiveTerroristLoses` / `m_iNumConsecutiveCTLoses` 的归零改为 cvar 开启时递减 1（下限 0）。

补丁：`work\src_backfill\v112_v4_consecutive_loss_aversion.patch`。

## 验证

- v143 server/client_panorama 构建均 `MSBUILD_EXIT=0`。
- 新 `server.dll`：13,187,584 字节，SHA-256
  `187c478ccb49975bd8d08c7d0574f111833067e223173adad77128d7a9ee7402`；
- 新 `client_panorama.dll`：24,855,552 字节，SHA-256
  `ad01f6b61ecb83096e890ea24c7091eea145334905df7493fafcda737c08dace`。
- 专用服务器 RCON `find mp_consecutive_loss_aversion` 显示 `= "1" game replicated`。

## 边界

- 未做多回合胜负后的实际 loss bonus 数值验证；
- 按 2023 消费函数的“减法 + clamp”形态重建，未逐字节对齐其他分支条件。
