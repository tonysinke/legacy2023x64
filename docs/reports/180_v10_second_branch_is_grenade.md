# 180 · V10 第二段分支归因更正：它是 grenade 堆叠掉落，不是 healthshot

- 日期：2026-12-16
- 关联：报告 131（V10 `CreateDroppedHealthshot`/`CSWeaponDrop` 重构）、报告 176（V61 healthshot 物品定义分支）
- 状态：**确认 2023 `CSWeaponDrop` 的第二段分支为 `WEAPONTYPE_GRENADE`（type 9）+ `mp_drop_grenade_enable` 的 grenade 堆叠掉落；2019 源码已有等价逻辑在 `CCSPlayer::HandleDropWeapon`。本轮无源码修改。**

## 一、2023 证据

`CCSPlayer::CSWeaponDrop` 第二段（`diff_round2b_decomp.txt:300-355`）：

- 条件：`pCSWeapon->GetWeaponType() == 9`，并读取一个 ConVar（`DAT_10a5bc50`）；
- 通过 2023 `server.dll` 的 ConVar 构造点识别该 ConVar：

```text
对象 0x10a5bc50：
  name    = "mp_drop_grenade_enable"
  default = "1"
  flags   = 0x80000
  help    = "Allows players to drop grenades."
```

- 分支内容：取主弹药类型/弹药数；弹药 <1 且 `bDropShield==0` 时返回 false；弹药 >1 时扣 1 发，按该武器物品定义名生成新实体并继续掉落流程。

## 二、为什么不是 healthshot

- 2019 源码 `src\game\shared\cstrike15\cs_weapon_id.h` 中 `WEAPONTYPE_GRENADE = 9`。
- 2023 测试资源 `items_game.txt`：
  - `weapon_healthshot` 的 `weapon_type` 为 `"StackableItem"`（对应 `WEAPONTYPE_STACKABLEITEM`，不是 9）；
  - `weapon_snowball` 的 `weapon_type` 为 `"Grenade"`（9）。
- 因此 type 9 + `mp_drop_grenade_enable` 分支是 grenade（包括雪球等可堆叠 grenade）的堆叠处理；
  报告 131 将其称为“第二条 healthshot 分支”是归因错误，应在后续引用中更正。

## 三、与 2019 源码的关系

`CSPlayer.cpp` 的 `CCSPlayer::HandleDropWeapon` 已有等价逻辑（当前行 15651-15691）：

```cpp
CSWeaponType type = pCSWeapon->GetWeaponType();
if ( type == WEAPONTYPE_GRENADE && mp_drop_grenade_enable.GetBool() )
{
    int nGrenAmmo = GetAmmoCount( pCSWeapon->GetPrimaryAmmoType() );
    if ( nGrenAmmo > 1 )
    {
        RemoveAmmo( 1, pCSWeapon->GetPrimaryAmmoType() );
#if !defined( NO_STEAM ) && !defined( NO_STEAM_GAMECOORDINATOR )
        ...
        CItemSelectionCriteria criteria;
        criteria.SetQuality( AE_NORMAL );
        criteria.BAddCondition( "name", k_EOperator_String_EQ, pCSWeapon->GetClassname(), true );
        pEnt = ItemGeneration()->GenerateRandomItem( ... );
        ...
#endif
        return true;
    }
}
```

即 2023 把这套逻辑放进了 `CSWeaponDrop` 本身（对所有调用者生效），而当前 2019 风格代码只在玩家主动 `HandleDropWeapon` 中做。
此外，当前 `mp_drop_grenade_enable` 定义为默认 `"0"`，与 2023 默认 `"1"` 不一致：

```cpp
ConVar mp_drop_grenade_enable( "mp_drop_grenade_enable", "0", FCVAR_RELEASE, "Allows players to drop grenades." );
```

## 四、后续实现注意事项

- 若把 grenade 分支移入 `CSWeaponDrop` 并把默认值改成 `"1"`，必须同时补 `NO_STEAM_GAMECOORDINATOR` 下的实体创建回退；
  当前 `#if` 块在 NO_STEAM 构建中会让 `nGrenAmmo > 1` 分支扣除 1 发后直接 `return true`，不创建掉落实体。
- 回退可复用 healthshot 的 `CreateNoSpawn + CEconItemView::Init + DispatchSpawn` 模式，但需验证 grenade/snowball 实体的
  物品定义绑定、默认弹药与 `Weapon_Drop` 后续行为。
- 本轮只做归因与证据；未改默认值、未移动分支，避免在 NO_STEAM 构建中引入“扣弹但不掉落”的回归。

## 五、结论

- 报告 131 的“第二段 healthshot 分支”应更正为“grenade 堆叠掉落分支”。
- 当前 V10 healthshot 主分支已按报告 176 对齐；grenade 堆叠分支仍需在 `CSWeaponDrop` 中重建，并与 `mp_drop_grenade_enable` 默认值 0→1 一并处理。
- 目标保持 active。
