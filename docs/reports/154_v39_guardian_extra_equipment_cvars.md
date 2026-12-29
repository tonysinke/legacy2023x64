# 154 · V39 候选：Guardian 额外装备/补弹 cvar 注册

- 日期：2026-12-15
- 关联：报告 141（缺失 cvar 清单）
- 状态：**已注册 `sv_guardian_extra_equipment_ct`、`sv_guardian_extra_equipment_t`、`sv_guardian_refresh_ammo_for_items_on_waves` 三个 cvar；本轮仅注册声明，未接线行为。**

## 一、候选与证据

2023 初始化数据：

| cvar | 默认 | flags | 帮助文本 |
| --- | --- | --- | --- |
| `sv_guardian_extra_equipment_ct` | `""` | `0x80000` = `FCVAR_RELEASE` | `Extra starting equipment for CT players in guardian modes` |
| `sv_guardian_extra_equipment_t` | `""` | `0x80000` = `FCVAR_RELEASE` | `Extra starting equipment for Terrorist players in guardian modes` |
| `sv_guardian_refresh_ammo_for_items_on_waves` | `""` | `0x80000` = `FCVAR_RELEASE` | `List of additional weapons to refill ammo on waves.` |

- 2023 `server.dll` 中三个 cvar 对象仅有初始化/析构引用，未发现直接的游戏逻辑引用。
- 当前 2019 源码中没有对应声明，也没有 `extra_equipment` / `refresh_ammo` 相关逻辑。
- 当前 Guardian 装备/补弹路径（`GuardianUpdateBotAccountAndWeapons`、`CheckRespawnWaves`）没有可安全复用的既有实现；本轮只补 cvar 声明。

## 二、改动

在 `shared\cstrike15\cs_gamerules.cpp` 添加：

```cpp
ConVar sv_guardian_extra_equipment_ct(
    "sv_guardian_extra_equipment_ct", "", FCVAR_RELEASE,
    "Extra starting equipment for CT players in guardian modes" );

ConVar sv_guardian_extra_equipment_t(
    "sv_guardian_extra_equipment_t", "", FCVAR_RELEASE,
    "Extra starting equipment for Terrorist players in guardian modes" );

ConVar sv_guardian_refresh_ammo_for_items_on_waves(
    "sv_guardian_refresh_ammo_for_items_on_waves", "", FCVAR_RELEASE,
    "List of additional weapons to refill ammo on waves." );
```

补丁：`work\src_backfill\v39_guardian_extra_equipment_cvars.patch`

## 三、构建与验证

- v143 server 构建成功：`SERVER_EXIT=0`，0 个 error；`cs_gamerules.cpp` 重编。
- 新 `server.dll`：13,135,360 字节，SHA-256
  `397b5a3abbc84c9c4d8c2c93547ccea7564fdbb91134d3a087bc6e8b3188e02c`。
- 上一版 `server.dll`（`43264970...`，13,134,336 字节）已备份为
  `csgo\bin\x64\server.dll.bak_preV39GuardianCvars_20261215`。
- DLL 字符串计数：三个 cvar 名和对应帮助文本均旧=0 → 新=1。
- 白名单缺失 cvar 警告：46 条 / 45 个唯一 → **43 条 / 42 个唯一**。
- 本地 `de_dust2` 40 秒进图存活；`Engine Error`=0、`Late precache`=0；
  `Failed to load models` 保持 2；`PrecacheScriptSound` 保持 3；无 csgo 崩溃事件。

## 四、边界

- 三个 cvar 当前只有注册声明，**没有行为接线**：Guardian 初始额外装备、每波补弹
  逻辑尚未实现。
- 2023 server 二进制中未发现这三个 cvar 的直接逻辑引用；若其使用位于客户端或已废弃，
  后续需要再核对。
- 官方安装、VPK、`vmtcache.txt` 未改；无残留游戏进程。
- 目标“23版x64源码层补齐”仍未完成，保持 active。

## 五、产物

- `work\src_backfill\v39_guardian_extra_equipment_cvars.patch`
- `work\src_backfill\cs_gamerules.cpp.origV39`
- `work\x64test\v39_guardian_extra_cvars\server.dll`、`server.pdb`、`server_build.log`
- `work\x64test\v39_guardian_extra_cvars\client_console_v39_local_20261215.log`
- `work\x64test\v39_guardian_extra_cvars\v39_guardian_extra_equipment_cvars_evidence.txt`
