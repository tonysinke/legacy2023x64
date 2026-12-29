# 242 · V121：`AMMO_TYPE_BUMPMINE` 弹药类型

- 日期：2026-12-16
- 关联：报告 241（V120）
- 状态：**新增 `AMMO_TYPE_BUMPMINE` 定义，并以 `ammo_grenade_limit_bumpmine` 注册到 `GetAmmoDef()`。**

## 依据与改动

- 2023 有 `ammo_grenade_limit_bumpmine` 与官方 `CBumpMine`/`CBumpMineProjectile`（当前源码仍缺武器/投射物类）；
- `weapon_csbase.h` 增加 `AMMO_TYPE_BUMPMINE` 字符串；
- `cs_gamerules.cpp` 的 `GetAmmoDef()` 增加
  `AddAmmoType( AMMO_TYPE_BUMPMINE, DMG_BLAST, TRACER_NONE, 0, 0, "ammo_grenade_limit_bumpmine", 0, 0, 0 )`。

补丁：`work\src_backfill\v121_v4_bumpmine_ammo.patch`。

## 验证

- v143 server/client_panorama 构建均 `MSBUILD_EXIT=0`。
- 新 `server.dll`：13,197,824 字节，SHA-256
  `bbe6d16d9968c366b94eea0012860a5aa01e7875bc30c2179dfeaefd809a1704`；
- 新 `client_panorama.dll`：24,862,208 字节，SHA-256
  `9efad9d19a33ac651facb24f4be2d7021a037c446746f8ece7380c67620beb0e`。

## 边界

- 只完成弹药类型/限制注册；弹跳雷武器类、投射物、投掷/布置/引爆行为仍未实现；
- 未做运行时验证。
