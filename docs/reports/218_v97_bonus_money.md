# 218 · V97：探索/毒圈波次 bonus 现金奖励

- 日期：2026-12-16
- 关联：报告 217（V96 direct loot list）
- 状态：**新增 bonus_explore_money / bonus_wave_money 玩家标志与 2 个 bonus cvar；tablet 探索奖励和毒圈波次奖励按标志叠加 bonus（并播放 Survival.BonusAward）。**

## 2023 依据

- 2023 `CTablet` 探索支付：基础奖励 `sv_dz_exploration_payment_amount * cash`，若玩家
  `bonus_explore_money` 标志为真，额外加
  `sv_dz_exploration_payment_amount_bonus * cash`，并播放 `Survival.BonusAward`；
- 2023 `CDangerZoneController::RewardBombWaveMoney`：基础奖励
  `sv_dz_zone_bombdrop_money_reward * cash`；若 `m_bHasWaveMoneyBonus` 标志为真，额外加
  `sv_dz_zone_bombdrop_money_reward_bonus * cash`，账号 reason 改为 `bomb_wave_2x`，播放
  `Survival.BonusAward`；
- cvar 默认/help：
  - `sv_dz_exploration_payment_amount_bonus` = `2`，
    “Number of BONUS cash bundles to award for exploring (if the player has the item/upgrade)”；
  - `sv_dz_zone_bombdrop_money_reward_bonus` = `5`，
    “How many bonus money stacks players are rewarded each danger zone wave when they have the bonus item”。

## 改动

- `cs_player.h/.cpp`：新增 `m_bHasExploreMoneyBonus`/`m_bHasWaveMoneyBonus`，构造清零；
- `weapon_tablet.cpp`：新增探索 bonus cvar，奖励/贡献分按 flag 叠加，播放音效；
- `dangerzone_controller.cpp`：新增波次 bonus cvar，奖励按 flag 叠加，reason/音效；
- `cs_gamerules_survival.cpp`：`SpawnItemFromLootList` 的 direct 模式处理
  `bonus_explore_money`/`bonus_wave_money` 并设置标志。

补丁：`work\src_backfill\v97_v4_bonus_money.patch`。

## 验证

- v143 server/client_panorama 构建均 `MSBUILD_EXIT=0`。
- 新 `server.dll`：13,169,152 字节，SHA-256
  `785400a718ed17c744319abb47b52de1e7b59e9c46ed56acc9e28ece0d3ff357`；
- 新 `client_panorama.dll`：24,854,528 字节，SHA-256
  `b2103da37d457b52cfdc867681b7f380c177766dfde3700c0dfdc3a035a19c9b`。
- 本地 `de_dust2` 40 秒存活；`Host_NewGame`=2、`Engine Error`=0、`Unable to localize`=0；
  `PrecacheScriptSound`=3、`Failed to load models`=2、`multiply defined`=1、
  `Too many proxies`=0。

## 边界

- 未实现 2023 spawn-equipment 新调用方；当前 bonus 标志只由 direct loot list 设置；
- 未实现 bonus 物品的实际掉落/拾取来源；未做运行时 bonus 金额验证。
