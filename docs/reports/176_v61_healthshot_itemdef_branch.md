# 176 · V61：V10 healthshot 掉落分支按物品定义判定

- 日期：2026-12-16
- 关联：报告 99/129–131（V10 healthshot 堆叠掉落）
- 状态：**已将 `CSWeaponDrop` Vector 重载的 healthshot 堆叠分支改为按 `WEAPON_HEALTHSHOT` 物品定义判定并移除 owner 限制；未做堆叠掉落运行时验证。**

## 一、2023 证据

- 2023 `CCSPlayer::CSWeaponDrop` 反编译（`diff_round2b_decomp.txt:159-355`）的第一段 healthshot 逻辑：
  - 先将 `pWeapon` 转为 `CWeaponCSBase*`；
  - 通过 `GetItemSchema()` 缓存 `weapon_healthshot` 物品定义；
  - 用 `pWeapon` 的物品定义与该 healthshot 定义比较，而不是 `CItem_Healthshot` 类型转换；
  - 比较成立后查询 `AMMO_TYPE_HEALTHSHOT` 的弹药数：`<1` 返回 false，`>1` 扣 1 并创建新的 healthshot 实体，然后继续常规掉落。
  - 该分支没有 `GetPlayerOwner() == this` 判断。
- 当前 2019 风格实现使用 `dynamic_cast<CItem_Healthshot*>` 且额外要求 `GetPlayerOwner() == this`，可能漏掉拾取后 owner 状态不同的 healthshot。

## 二、改动

修改 `server\cstrike15\cs_player.cpp` 的 `CCSPlayer::CSWeaponDrop( CBaseCombatWeapon*, Vector, bool )`：

1. 将 `CWeaponCSBase *pCSWeapon = dynamic_cast<CWeaponCSBase*>(pWeapon)` 提前；
2. healthshot 分支改为：
   ```cpp
   if ( pCSWeapon && pCSWeapon->IsA( WEAPON_HEALTHSHOT ) )
   {
       if ( CItem_Healthshot *pHealthshot = dynamic_cast< CItem_Healthshot* >( pWeapon ) )
       {
           ...
       }
   }
   ```
   `IsA(WEAPON_HEALTHSHOT)` 走 `GetCSWeaponID()`，本质是物品定义比较；`dynamic_cast` 只用于调用仅 `CItem_Healthshot` 提供的 `GetPrimaryAmmoType()`/`CreateDroppedHealthshot()`；
3. 删除 `pHealthshot->GetPlayerOwner() == this` 限制；
4. 保留原有扣 1 发、创建新 healthshot、`SetPreviousOwner( this )`、替换局部 `pWeapon` 后继续常规掉落的流程。

补丁：`work\src_backfill\v61_healthshot_itemdef_branch.patch`。

## 三、构建与验证

- v143 server 构建：`MSBUILD_EXIT=0`，0 个 error；`cs_player.cpp` 重编，链接仅保留既有 `LNK4042`/`LNK4098` 警告。
- 新 `server.dll`：13,155,840 字节，SHA-256
  `44abc034e846df56a287018a3c64b7e9a56b197f7f1bed0980270114030a532a`。
- 上一版 V60 `server.dll`（13,155,840 字节，SHA `23bda6b8...`）已备份为
  `csgo\bin\x64\server.dll.bak_preV61HealthshotItemDef_20261216`。
- 本地 `de_dust2` 40 秒：
  - 进程存活，模块列表加载 `d:\csgo_x64test_dsh\csgo\bin\x64\server.dll`；
  - `Host_NewGame` 2、`Engine Error` 0、`Unable to localize` 0、`PNG load error` 0；
  - `PrecacheScriptSound` 3、`Failed to load models` 2、`multiply defined` 1。

## 四、边界

- 2023 反编译中的第二段 healthshot 分支（`GetWeaponType() == 9` 且带 `param_6`/`bDropShield` 判断）仍未重建；本轮只对齐第一段物品定义分支。
- `WEAPON_HEALTHSHOT` 在 2019 源码中对应 `weapon_healthshot` 物品定义；2023 是否在该判断中使用相同的 `CSWeaponID` 语义仍需后续结合 2023 物品定义/枚举确认。
- 未实际执行 healthshot 数量 >1 的丢弃、死亡掉落或拾取后再次丢弃测试。
- 资源层、官方安装、VPK、`vmtcache.txt` 未改。目标保持 active。

## 五、产物

- `work\src_backfill\v61_healthshot_itemdef_branch.patch`
- `work\src_backfill\cs_player.cpp.origV61`
- `work\x64test\v61_healthshot_itemdef_branch\server.dll`、`server_build.log`
- `work\x64test\v61_healthshot_itemdef_branch\client_console_v61_local_20261216.log`
- `work\x64test\v61_healthshot_itemdef_branch\v61_healthshot_itemdef_branch_evidence.txt`
