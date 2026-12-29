# 212 · V91：补 Tablet DronePilot 升级类型与 fallback tokens

- 日期：2026-12-16
- 关联：报告 209（ExoJump tokens）
- 状态：**按 2023 `prop_weapon_upgrade_tablet_dronepilot` 路径确认 `TABLET_UPGRADE_DRONEPILOT=3` 并加入枚举；客户端补 7 个 DronePilot 相关 fallback token。实际无人机接管逻辑尚未实现。**

## 2023 依据

- 2023 `SpawnItemFromLootList` 的直接发放分支在比较
  `prop_weapon_upgrade_tablet_dronepilot` 后，若玩家有 `weapon_tablet`，调用
  `CTablet::SetTabletUpgrade(3, false)`（`0x105BA5F0`，官方符号为
  `CTablet::SetTabletUpgrade`）；
- 当前 2019 `tablet_upgrade_type_t` 只有 HIGHRES/DRONEINTEL/ZONEINTEL，
  官方新增值 3 对应 DronePilot。

## 改动

- `weapon_tablet.h`：在 `TABLET_UPGRADE_ZONEINTEL` 后新增
  `TABLET_UPGRADE_DRONEPILOT`（值 3），`TABLET_UPGRADE_COUNT` 自动变为 4；
- `clientmode_csnormal.cpp`：fallback 表新增 7 个 DronePilot 文本 token（来自官方中文资源）。

补丁：`work\src_backfill\v91_v4_tablet_dronepilot_enum_tokens.patch`。

## 验证

- v143 server/client_panorama 构建均 `MSBUILD_EXIT=0`。
- 新 `server.dll`：13,167,104 字节，SHA-256
  `458acb79fcb4573cda9c5fe63122eb1529806b461ac3e8200374946f245fd97f`；
- 新 `client_panorama.dll`：24,854,016 字节，SHA-256
  `6b44b56066d31b6a94b4272376fa45344471f35bc8757f9b4c612b8f07744ff9`。
- 本地 `de_dust2` 40 秒存活；`Host_NewGame`=2、`Engine Error`=0、`Unable to localize`=0；
  `PrecacheScriptSound`=3、`Failed to load models`=2、`multiply defined`=1、
  `Too many proxies`=0。

## 边界

- 仅加枚举与 fallback token；**未实现**无人机接管/操控行为、Tablet 通知表项、`prop_weapon_upgrade_tablet_dronepilot` 的 true-mode loot 发放路径；
- `TABLET_UPGRADE_COUNT` 从 3→4 会改变 `m_flUpgradeExpirationTime` 网络数组长度；server/client 已同步构建，尚未做运行时升级验证。
