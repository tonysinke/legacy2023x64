# 222 · V101：DronePilot 平板升级实体与通知接线

- 日期：2026-12-16
- 关联：报告 192（DronePilot 枚举/token）、报告 218（direct loot list）
- 状态：**补上 `prop_weapon_upgrade_tablet_dronepilot` 实体类、DronePilot 拾取提示与平板通知/NONE 状态；实际无人机操控逻辑仍未实现。**

## 改动

- `br_items.cpp`：
  - 新增 `CPhysPropWeaponUpgradeTabletDronePilot`，沿用 `upgrade_tablet_drone.mdl`；
  - `LINK_ENTITY_TO_CLASS( prop_weapon_upgrade_tablet_dronepilot, ... )`；
  - 拾取时 `ClientPrint(..., "#TabletUpgradeDronePilot")`。
- `weapon_tablet.h/.cpp`：
  - 新增 `TABLET_NOTIFICATION_UPGRADE_DRONEPILOT_NONE` / `READY` 枚举及通知表项，token 分别为
    `#TabletNotification_UpgradeDronePilotNone` / `#TabletNotification_UpgradeDronePilotReady`；
  - `SetTabletUpgrade( TABLET_UPGRADE_DRONEPILOT )` 设置高亮色并推送 NONE 通知，避免落入
    “No highlight color defined” 断言；
  - `UpdateTabletNotifications` 对已有 DronePilot 升级重推 NONE 通知。

补丁：`work\src_backfill\v101_v4_tablet_dronepilot.patch`。

## 验证

- v143 server/client_panorama 构建均 `MSBUILD_EXIT=0`。
- 新 `server.dll`：13,184,000 字节，SHA-256
  `a980906cb040bd061646717e220b4569bbb0e863f78b063dfc94f2379294430c`；
- 新 `client_panorama.dll`：24,854,528 字节，SHA-256
  `5a8d1c85b3ca16fc5d7368e593d1915236e8a59e24707d9f3791c7b65432eace`。
- 本地 `de_dust2` 40 秒存活；`Engine Error`=0、`Too many proxies`=0。
- 专用服务器 RCON 执行 `ent_create prop_weapon_upgrade_tablet_dronepilot` 未导致崩溃（未验证实际拾取/UI 通知）。

## 边界

- `NONE`/`READY` 的切换逻辑未实现，当前固定推送 NONE；实际无人机接管/远程操控未实现；
- 通知表颜色/时长为占位值，未从 2023 二进制精确回填；
- 未做人类玩家拾取该升级实体的运行时验证。
