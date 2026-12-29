# 217 · V96：`SpawnItemFromLootList` 直接发放模式与 warmup 武器列表

- 日期：2026-12-16
- 关联：报告 127–128（V7 loot list）、报告 212（DronePilot 枚举）
- 状态：**新增第 7 个 `bDirectToPlayer` 参数；直接处理 cash/exojump/chute/DronePilot 升级；`SpawnSurvivalPlayer` warmup 分支优先使用 `warmup_weapon_list` loot list。**

## 2023 依据

- 2023 `SpawnItemFromLootList` 有额外 bool 参数：为真时
  - `item_cash` 直接 `AddAccount`（用于 warmup/装备列表）；
  - `prop_weapon_upgrade_exojump` → 玩家 ExoJump 状态；
  - `prop_weapon_upgrade_chute` → `GiveParachute()`；
  - `prop_weapon_upgrade_tablet_dronepilot` → 若玩家有 tablet，`SetTabletUpgrade(3,false)`；
  - 其余物品仍按普通世界实体生成。
- 2023 `SpawnSurvivalPlayer` 的 warmup 分支通过 `CBrConfig::GetLootList("warmup_weapon_list")`
  查找列表后以 direct 模式调用；当前源码原先直接给 `sv_dz_warmup_weapon`。

## 改动

- `cs_gamerules_survival.h`：`SpawnItemFromLootList` 增加 `bool bDirectToPlayer = false`；
- `cs_gamerules_survival.cpp`：
  - 函数定义同步加参数，并在物品循环中实现 cash/ExoJump/chute/DronePilot 直发分支；
  - `SpawnSurvivalPlayer` warmup 分支优先调用 `warmup_weapon_list`（direct=true），无列表时回退 `sv_dz_warmup_weapon`。

补丁：`work\src_backfill\v96_v4_lootlist_direct.patch`。

## 验证

- v143 server/client_panorama 构建均 `MSBUILD_EXIT=0`。
- 新 `server.dll`：13,169,152 字节，SHA-256
  `98fcfa315f406dc871c93105da3fc5fef4f5fc6d074f1732367b2c5defc5d6b3`；
- 新 `client_panorama.dll`：24,854,528 字节，SHA-256
  `818195d4223f192ee3a4fb555e2b412dfb8ae9d4203712b97cc8f49fbf553d23`。
- 本地 `de_dust2` 40 秒存活；`Host_NewGame`=2、`Engine Error`=0、`Unable to localize`=0；
  `PrecacheScriptSound`=3、`Failed to load models`=2、`multiply defined`=1、
  `Too many proxies`=0。

## 边界

- 未实现 `bonus_explore_money`/`bonus_wave_money` 的 direct 处理（2023 会设置玩家 bonus 状态）；
- 未实现 2023 的 spawn-equipment（`#CSGO_SrvlSpawnEquipAlert`）新调用方；
- 未做实际 `warmup_weapon_list` 运行时验证（取决于资源数据是否包含该列表）。
