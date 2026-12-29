# 247 · V126：`sv_prime_accounts_only` 初步接入

- 日期：2026-12-16
- 关联：报告 246（V125）
- 状态：**`CCSPlayer::UpdateInventory` 在 cvar 开启、存在 inventory SOC 且非 prime 时发送 `kickid_ex`。**

## 依据与改动

- 2023 cvar `sv_prime_accounts_only`（默认 0，RELEASE），help：
  “When this setting is enabled only prime users can connect to this game server.”；
- 源码已有 `CCSPlayerInventory::IsPrimeAccount()`（检查 GameAccountClient 的 elevated_state）；
- `cs_player.cpp` 的 `UpdateInventory` 增加检查：若 cvar 开启、`m_Inventory.GetSOC()` 存在且
  `!m_Inventory.IsPrimeAccount()`，则发送 `kickid_ex … "Prime only server"` 并返回；
- 默认 cvar 0，不改变现有行为。

补丁：`work\src_backfill\v126_v4_prime_only_server.patch`。

## 验证

- v143 server 构建 `MSBUILD_EXIT=0`；client 未改，保持 V125。
- 新 `server.dll`：13,198,848 字节，SHA-256
  `118c7bbe5e1bb3d97b9c4372903c972decfd36cf466ee30e14086fc54b8e6c20`。

## 边界

- 未验证 SOC 中 GameAccountClient 尚未到达时是否会误判为非 prime（`IsPrimeAccount()` 在 account 为空时返回 false）；
- 未做开启 cvar 的实际连接/踢出测试。
