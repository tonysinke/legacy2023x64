# 129 · V10 底层修复：NO_STEAM 下 `CItem_Healthshot::DropHealthshot` 的堆叠掉落回退

> 更新（报告 130）：`CSWeaponDrop` 的 Vector 重载已增加 healthshot 堆叠保护（直接调用/死亡掉落路径），复用本报告的 NO_STEAM 回退。详见 [reports/130_v10_csweapondrop_healthshot_guard.md](130_v10_csweapondrop_healthshot_guard.md)。

- 日期：2026-12-15
- 关联：报告 99（V10 差异）；V10 的 2023 `CSWeaponDrop` 重构仍未回填
- 状态：**已修复 NO_STEAM 构建下 healthshot 堆叠掉落的空操作问题。** 这属于 V10 的底层行为修复，不等同于完成 2023 `CSWeaponDrop` 的 healthshot 分支对齐。

## 一、问题证据

- `public\tier0\platform.h` 在非 PS3 分支无条件定义 `NO_STEAM_GAMECOORDINATOR`（124–133 行），当前 x64 构建同样生效。
- `cs_gamerules_survival.cpp` 中 `SpawnItem` 的 `[CSGO2019] Partner depot...` 注释明确说明：ItemGeneration 块被编译掉，必须按 schema 项定义创建实体并绑定 `CEconItemView` 后再 `DispatchSpawn`。
- `CItem_Healthshot::DropHealthshot()` 在 `iAmount > 1` 分支中：
  - 先执行 `pPlayer->RemoveAmmo(1, AMMO_TYPE_HEALTHSHOT)`；
  - 随后整个“创建新 healthshot 拾取物”的逻辑包在
    `#if !defined(NO_STEAM) && !defined(NO_STEAM_GAMECOORDINATOR)` 中；
  - 因此当前 NO_STEAM 构建下会**扣掉一发弹药却不生成拾取物**。

## 二、源码修复

修改文件：`src\game\shared\cstrike15\item_healthshot.cpp`

- 保留原有 ItemGeneration 路径（非 NO_STEAM 构建）。
- 在 `#else`（NO_STEAM / NO_STEAM_GAMECOORDINATOR）分支增加直接创建回退：
  1. `GetItemSchema()->GetItemDefinitionByName("weapon_healthshot")`；
  2. `CBaseEntity::CreateNoSpawn(pItemDef ? pItemDef->GetItemClass() : "weapon_healthshot", EyePosition(), vec3_angle, NULL)`；
  3. 若存在 schema 定义，则通过 `IHasAttributes` / `CEconItemView::Init(defIndex, AE_USE_SCRIPT_VALUE, AE_USE_SCRIPT_VALUE, 0)` 绑定物品定义；
  4. `dynamic_cast<CItem_Healthshot*>`；非 healthshot 时 `UTIL_Remove`；
  5. 与 ItemGeneration 路径共用后续 `DispatchSpawn`、`SetSolidFlags`、`Weapon_Drop`、`SetPreviousOwner`、`m_flDroppedAtTime`、`AddPriorOwner` 逻辑。

补丁：

- `work\src_backfill\item_healthshot_drop_nosteam_fallback.patch`
- 原文件：`work\src_backfill\item_healthshot.cpp.origV10`

## 三、验证

- v143 server 构建成功：`SERVER_EXIT=0`，构建日志 0 个 error；`item_healthshot.cpp` 被重编。
- 产物：`server.dll` 13,129,216 字节，SHA-256
  `9a854129a94c331bbf02f6e3d70b70d35c8345f0d6db54d7d0fc4b45741095a4`。
- 上一版 `server.dll`（`de482a84...`）已备份为
  `csgo\bin\x64\server.dll.bak_preV10HealthshotFallback_20261215`。
- 编译分支检查：本次 `item_healthshot.obj` 中
  `ItemGeneration`=0、`GenerateRandomItem`=0，`CreateNoSpawn`=1、`GetItemSchema`=1，证明 NO_STEAM 回退分支被编入。
- 本地 `de_dust2` 40 秒进图存活；客户端日志 `Engine Error`=0、`Late precache`=0，无 csgo 崩溃事件；仅有既有的 2 条模型加载失败与 2 条 sound script 预缓存失败。

## 四、边界

- 未在实际游戏内执行“持有 >1 个 healthshot 并 drop”的操作，因此拾取物生成与 Weapon_Drop 的完整运行时链路未验证。
- 未回填 2023 `CSWeaponDrop` 中新增的 healthshot 分支及直接调用路径；`DropHealthshot` 仍是当前手动 drop 的主路径。V10 仍需继续对齐。
- 本次只验证 server；`DropHealthshot` 的实现位于 `#ifndef CLIENT_DLL`，客户端不受影响。
- 官方安装、VPK、`vmtcache.txt` 未改；无残留游戏进程。
- 目标“23版x64源码层补齐”仍未完成，保持 active。

## 五、产物

- `work\src_backfill\item_healthshot_drop_nosteam_fallback.patch`
- `work\src_backfill\item_healthshot.cpp.origV10`
- `work\x64test\v10_healthshot\server.dll`、`server.pdb`、`server_build.log`
- `work\x64test\v10_healthshot\client_console_v10_local_20261215.log`
- `work\x64test\v10_healthshot\v10_healthshot_evidence.txt`
