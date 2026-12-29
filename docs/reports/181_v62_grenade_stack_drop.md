# 181 · V62：V10 grenade 堆叠掉落移入 `CSWeaponDrop` 并补 NO_STEAM 回退

- 日期：2026-12-16
- 关联：报告 131（V10 healthshot 重构）、报告 180（第二段分支归因为 grenade）
- 状态：**已在 `CSWeaponDrop` 增加 `WEAPONTYPE_GRENADE` 堆叠分支，新增统一实体创建 helper（含 NO_STEAM 回退），并把 `mp_drop_grenade_enable` 默认值改为 2023 的 `"1"`；未做 grenade/snowball 运行时验证。**

## 一、2023 证据

- 2023 `CSWeaponDrop` 第二段（`diff_round2b_decomp.txt:300-355`）条件：
  - `pCSWeapon->GetWeaponType() == 9`（2019 `WEAPONTYPE_GRENADE`）；
  - ConVar `mp_drop_grenade_enable`（2023 对象 `0x10a5bc50`，默认 `"1"`，help
    `Allows players to drop grenades.`，flags `0x80000` = `FCVAR_RELEASE`）；
  - 弹药数 <1 且未 `bDropShield` 时返回 false；弹药 >1 时扣 1 发并创建同物品定义的新实体后继续掉落。
- `items_game.txt` 中 `weapon_healthshot` 为 `StackableItem`、`weapon_snowball` 为 `Grenade`；
  因此该分支是 grenade（含雪球等）的堆叠掉落，不是 healthshot。
- 2019 源码原有等价逻辑在 `CCSPlayer::HandleDropWeapon`，但：
  - 不在 `CSWeaponDrop` 内，死亡掉落/其它调用者不会触发；
  - `mp_drop_grenade_enable` 默认 `"0"`，与 2023 `"1"` 不一致；
  - 实体创建块在 `NO_STEAM_GAMECOORDINATOR` 下被编译掉，堆叠弹药会“扣 1 发但无掉落实体”。

## 二、改动

修改 `server\cstrike15\cs_player.cpp`：

1. `mp_drop_grenade_enable` 默认值 `"0"` → `"1"`。
2. 新增文件内 helper：
   ```cpp
   static CWeaponCSBase *CreateStackableWeaponDropEntity( CCSPlayer *pPlayer, CWeaponCSBase *pSourceWeapon );
   ```
   - 非 NO_STEAM：沿用 `CItemSelectionCriteria` + `ItemGeneration()->GenerateRandomItem`（name = 源武器 classname）；
   - NO_STEAM：按源武器 `GetItemDefinition()->GetItemClass()` `CreateNoSpawn`，用 `IHasAttributes` 绑定
     `CEconItemView::Init(defidx, AE_USE_SCRIPT_VALUE, AE_USE_SCRIPT_VALUE, 0)`（与 V10 healthshot 回退同模式）；
   - 统一 `DispatchSpawn` 并返回 `CWeaponCSBase*`。
3. `CCSPlayer::CSWeaponDrop( Vector, bool )` 在 healthshot 分支后新增：
   - 条件 `pCSWeapon && GetWeaponType()==WEAPONTYPE_GRENADE && mp_drop_grenade_enable.GetBool()`；
   - 弹药 <1 且 `!bDropShield` 返回 false；
   - 弹药 >1：`RemoveAmmo(1, GetPrimaryAmmoType())`，调用 helper 创建新 grenade，
     `SetPreviousOwner(this)`，替换局部 `pWeapon`/`pCSWeapon` 后继续原有掉落流程。
4. `CCSPlayer::HandleDropWeapon` 的原 grenade 堆叠块改为调用同一 helper，删除重复的
   `#if !NO_STEAM` 实体创建代码；在 NO_STEAM 下不再只扣弹不创建实体。

补丁：`work\src_backfill\v62_grenade_stack_drop.patch`。

## 三、构建与验证

- v143 server 构建：`MSBUILD_EXIT=0`，0 个 error；`cs_player.cpp` 重编；新增 1 条既有风格 C4189 警告。
- 新 `server.dll`：13,157,376 字节，SHA-256
  `46b1b81d2905965a1ff8a0628d3f3b184bdd30fb407a6521f83e532d46f1568d`。
- 上一版 V61 `server.dll`（13,155,840 字节，SHA `44abc034...`）已备份为
  `csgo\bin\x64\server.dll.bak_preV62GrenadeStackDrop_20261216`。
- 本地 `de_dust2` 40 秒：
  - 进程存活，模块列表加载 `d:\csgo_x64test_dsh\csgo\bin\x64\server.dll`；
  - `Host_NewGame` 2、`Engine Error` 0、`Unable to localize` 0、`PNG load error` 0；
  - `PrecacheScriptSound` 3、`Failed to load models` 2、`multiply defined` 1。

## 四、边界

- 未实际执行 grenade/snowball 弹药 >1 的玩家主动丢弃、死亡掉落或拾取测试；NO_STEAM 回退的
  item view 绑定/默认弹药/物理掉落行为需运行时确认。
- 新实体创建使用源武器的物品定义/classname；未逐项验证 `weapon_snowball` 等可堆叠 grenade 的
  生成结果与 2023 `ItemGeneration` 路径完全一致。
- 仅重建/部署 server；未重建 client；资源层未改。目标保持 active。

## 五、产物

- `work\src_backfill\v62_grenade_stack_drop.patch`
- `work\src_backfill\cs_player.cpp.origV62`
- `work\x64test\v62_grenade_stack_drop\server.dll`、`server_build.log`
- `work\x64test\v62_grenade_stack_drop\client_console_v62_local_20261216.log`
- `work\x64test\v62_grenade_stack_drop\v62_grenade_stack_drop_evidence.txt`
