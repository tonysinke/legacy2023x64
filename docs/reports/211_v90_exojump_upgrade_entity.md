# 211 · V90：ExoJump 升级实体、使用动作与进度条

- 日期：2026-12-16
- 关联：报告 204–210（ExoJump cvars/网络字段/落地伤害/跳跃脉冲/token）
- 状态：**按 2023 `prop_weapon_upgrade_exojump` 实体实现服务端升级物，并接入 13 号 BlockingUseAction、进度条与 ExoJump 状态；拾取后设置 `m_bHasExoJump`，先前 V89 的跳跃/落地效果即可生效。**

## 2023 依据

- 实体工厂 `0x1058BE60` 注册 `prop_weapon_upgrade_exojump`；
- 类型方法：
  - 构造：`m_prolongeduse` action = `0xD`（13）；
  - `GetModelPath` → `models/props_survival/upgrades/exojump.mdl`；
  - `GetProlongedUsePriority` 可使用时返回 6；
  - `OnProlongedUseStarted` 播放 `Survival.ParachuteEquipping`；
  - `GetProlongedUsedByOtherMessage` → `#SFUIHUD_InfoPanel_EquippingExoJump_Other`；
  - `CanUseUpgrade` 检查 `m_bHasExoJump`，已有则打印 `#SFUI_AlreadyHaveExoJump`；
  - `UseUpgrade` 发送 `item_pickup_slerp`（behavior=3）、设置 ExoJump、打印 `#SFUI_ExoJumpEquipped`、播放 `Survival.ArmorPickup`。

## 改动

- `br_items.cpp`：新增 `CPhysPropWeaponUpgradeExoJump` 并 `LINK_ENTITY_TO_CLASS`；
- `cs_gamerules_survival.cpp`：`UTIL_PrecacheOther("prop_weapon_upgrade_exojump")`；
- `cs_shareddefs.h`：新增 `k_CSPlayerBlockingUseAction_EquippingExoJump = 13`，`MaxCount` 改 14；
- `cs_player_shared.h`：新增 `k_EPriority_ExoJump`（位于 Parachute 后，优先级值 6）；
- `csgo_hudprogressbar.cpp`：13 号动作映射到 `exojump.svg` 与 ExoJump 进度条 token。

补丁：`work\src_backfill\v90_v4_exojump_upgrade_entity.patch`。

## 验证

- v143 server/client_panorama 构建均 `MSBUILD_EXIT=0`。
- 新 `server.dll`：13,167,104 字节，SHA-256
  `01550c80e2862554e5beefa1ea808422dd57c28fa8c305b8938c463a625ba295`；
- 新 `client_panorama.dll`：24,852,992 字节，SHA-256
  `82fb1c93d0096aa3ff8c5d168627570aa0a93ee22aa1f67d8d84bb465d39f1a2`。
- 本地 `de_dust2` 40 秒存活；`Host_NewGame`=2、`Engine Error`=0、`Unable to localize`=0；
  `PrecacheScriptSound`=3、`Failed to load models`=2、`multiply defined`=1、
  `Too many proxies`=0。

## 边界

- 未把 `prop_weapon_upgrade_exojump` 加入 loot list/物品配置；当前可由地图/控制台直接生成该实体触发；
- 未做实际长时间使用/拾取/进度条 UI 运行时验证；
- 优先级枚举在 ExoJump 后顺延（Hostage/HeavyArmor/Bomb 数值整体 +1），与原符号使用一致。
