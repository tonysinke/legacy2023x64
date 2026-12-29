# 224 · V103：DronePilot 通知 NONE/READY 状态

- 日期：2026-12-16
- 关联：报告 222（V101 DronePilot 实体/通知）
- 状态：**DronePilot 通知按当前是否存在 `CDrone` 在 NONE/READY 间切换；实际无人机接管/操控仍未实现。**

## 改动

`weapon_tablet.cpp`：

- 新增 `GetTabletDronePilotNotification()`：遍历 `IDrone::AutoList()`，存在任意 `CDrone` 时返回
  `TABLET_NOTIFICATION_UPGRADE_DRONEPILOT_READY`，否则返回
  `TABLET_NOTIFICATION_UPGRADE_DRONEPILOT_NONE`；
- `SetTabletUpgrade` 与 `UpdateTabletNotifications` 的 DronePilot 分支改用该结果。

补丁：`work\src_backfill\v103_v4_dronepilot_ready_state.patch`。

## 验证

- v143 server/client_panorama 构建均 `MSBUILD_EXIT=0`。
- 新 `server.dll`：13,184,000 字节，SHA-256
  `07b9983d7f5b663846e1faab575018078cb11520cc4d8bc5a7287ad0113f54e8`；
- 新 `client_panorama.dll`：24,854,528 字节，SHA-256
  `fce8ec8480856822756b733c7a062eb5fa55340aa5741731ce401bffe7b67900`（见证据文件为准）。
- 干净日志本地 `de_dust2` 40 秒存活；`Unable to localize`=0、`Engine Error`=0、
  `Host_NewGame`=2、`PrecacheScriptSound`=3、`Failed to load models`=2、
  `multiply defined`=1、`PNG load error`=0、`Too many proxies`=0。

## 边界

- READY/NONE 仅按“世界中是否存在任意 `CDrone`”判断，未实现真实的最近无人机接管/远程操控；
- 未在持有 DronePilot 升级且地图中存在无人机的场景下做运行时 UI 验证。
