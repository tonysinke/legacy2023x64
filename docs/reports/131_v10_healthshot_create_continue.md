# 131 · V10 对齐：`CreateDroppedHealthshot` helper 与 `CSWeaponDrop` 创建新实体后继续流程

- 日期：2026-12-15
- 关联：报告 99（V10 差异）、报告 129（NO_STEAM 回退）、报告 130（直接调用保护）
- 状态：**已将 healthshot 堆叠掉落拆分为“扣一发→创建新 healthshot→继续 CSWeaponDrop 常规掉落流程”的结构，更接近 2023 的 Vector 重载实现。**

## 一、2023 行为对照

- overlay 确认 2023 `0x10474b70` = `CCSPlayer::CSWeaponDrop(CBaseCombatWeapon *, Vector, bool)`（Vector 重载）。
- 2023 函数开头在 healthshot 弹药 >1 时：
  - 消耗一发 healthshot；
  - 创建新的 healthshot 拾取物；
  - 将后续 `CSWeaponDrop` 的 `pWeapon`/`pCSWeapon` 切换到新实体并继续常规掉落实体流程；
  - 另有 `GetWeaponType()==9` 的 healthshot 检查分支。
- 报告 130 的实现是直接调用 `DropHealthshot()` 后返回，虽然完成掉落，但没有继续走 `CSWeaponDrop` 的后续流程。

## 二、本轮改动

### 1. 抽取 `CItem_Healthshot::CreateDroppedHealthshot( CCSPlayer *pPlayer )`

- `item_healthshot.h`：在 `#ifndef CLIENT_DLL` 中新增声明；
- `item_healthshot.cpp`：
  - 将原 `DropHealthshot()` 内的拾取物创建逻辑抽出；
  - 非 NO_STEAM：保留 `CItemSelectionCriteria` + `ItemGeneration()->GenerateRandomItem` 路径；
  - NO_STEAM：保留 schema 直接创建 + `CEconItemView` 绑定回退（报告 129）；
  - 成功时 `DispatchSpawn` 并返回 `CItem_Healthshot*`。
- `DropHealthshot()` 现在调用该 helper，再走原有手动掉落的 `Weapon_Drop`/owner 记录逻辑。

### 2. `CSWeaponDrop` Vector 重载

```cpp
if ( CItem_Healthshot *pHealthshot = dynamic_cast< CItem_Healthshot* >( pWeapon ) )
{
    if ( pHealthshot->GetPlayerOwner() == this )
    {
        int nHealthAmmo = GetAmmoCount( pHealthshot->GetPrimaryAmmoType() );
        if ( nHealthAmmo < 1 )
            return false;
        if ( nHealthAmmo > 1 )
        {
            RemoveAmmo( 1, AMMO_TYPE_HEALTHSHOT );
            CItem_Healthshot *pNewHealthshot = pHealthshot->CreateDroppedHealthshot( this );
            if ( !pNewHealthshot )
                return false;
            pNewHealthshot->SetPreviousOwner( this );
            pWeapon = pNewHealthshot;
        }
    }
}
```

- 扣一发后创建新 healthshot，设置 previous owner，替换局部 `pWeapon`，随后继续常规 `ShowWeaponWorldModel`、Survival 高亮、`Weapon_Drop`、`AddPriorOwner`、世界模型、`m_flDroppedAtTime` 等流程；
- 手动 `DropWeapon` 仍走 `DropHealthshot`，不重复处理；
- 已修复的 NO_STEAM 创建回退被 helper 复用。

## 三、构建与验证

- v143 server 构建成功：`SERVER_EXIT=0`，0 个 error；`item_healthshot.cpp`、`cs_player.cpp` 均重编。
- 新 `server.dll`：13,129,728 字节，SHA-256
  `533097087fb4530e6a70c8afe83deb1d1d297c63a09bd963b2eec1585d85091e`。
- 上一版 `server.dll`（`51e77f37...`）已备份为
  `csgo\bin\x64\server.dll.bak_preV10Continue_20261215`。
- 本地 `de_dust2` 40 秒进图存活；`Engine Error`=0、`Late precache`=0，无 csgo 崩溃事件；仅有既有的 2 条模型加载失败与 2 条 sound script 预缓存失败。

## 四、边界

- 未实际执行 >1 healthshot 的直接掉落/死亡掉落运行时测试；验证仅为编译、源码检查与启动回归。
- 2023 healthshot 块里还有若干状态辅助调用（owner/网络状态/其他分支）未逐行映射；当前通过 helper、`SetPreviousOwner` 与 CSWeaponDrop 常规逻辑近似。
- 2023 的第二条 healthshot 分支基于 `GetWeaponType()==9`；当前主要依赖 `dynamic_cast<CItem_Healthshot*>`，对所有实际 healthshot 实体的覆盖未单独验证。
- V10 逐行验证仍可继续；当前核心堆叠掉落结构与 2023 更接近。
- 官方安装、VPK、`vmtcache.txt` 未改；无残留游戏进程。
- 目标“23版x64源码层补齐”仍未完成，保持 active。

## 五、产物

- `work\src_backfill\v10continue_item_healthshot.h.patch`
- `work\src_backfill\v10continue_item_healthshot.cpp.patch`
- `work\src_backfill\v10continue_cs_player.cpp.patch`
- `work\x64test\v10_continue\server.dll`、`server.pdb`、`server_build.log`
- `work\x64test\v10_continue\client_console_v10continue_local_20261215.log`
- `work\x64test\v10_continue\v10_continue_evidence.txt`
