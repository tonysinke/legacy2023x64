# 127 · V7 `CItemCash` 现金数量、mega bundle 与 `item_pickup_slerp` 回填

> 更新（报告 128）：已在 `SpawnItemFromLootList` 增加 `item_cash_block → "paradrop_cash" / CASH_SPAWN_MEGA_BUNDLE` 分支，使 V7 mega 路径可由 loot 列表触达；其余 2023 掉落函数差异仍未回填。详见 [reports/128_v7_mega_loot_branch.md](128_v7_mega_loot_branch.md)。

- 日期：2026-12-15
- 关联：报告 95、99（V7 差异确认）；报告 126（V2 资源回填）
- 状态：**V7 `CItemCash::MyTouch` 的 2023 行为及支撑字段/ConVar/`Spawn`/`Precache`/`UTIL_SpawnPhysicalCash` 已回填，v143 server 构建成功。** 2023 中传入 `spawnType==2` 的调用方（解压出的 `paradrop_cash` 路径）尚未回填，故 mega bundle 分支目前没有当前调用方触发；`CASH_SPAWN_MEGA_BUNDLE` 为按行为命名的枚举值 2（2023 二进制仅能确认数值 2）。

## 一、V7 关键证据

- 2023 `CItemCash::MyTouch`：VA `0x10581a20`，大小 1033 字节；对应当前 `item_cash.cpp` 的 `CItemCash::MyTouch`。
- 2023 `CItemCash::Spawn`：VA `0x10581fb0`，大小 565 字节。
- `FUN_102eb4b0` 经 2019/2023 函数匹配确认是
  `?DispatchParticleEffect@@YAXPBDVVector@@VQAngle@@PAVCBaseEntity@@HPAVIRecipientFilter@@@Z`。
- `FUN_101fd3d0` 判定为 `CBaseEntity::CalcAbsolutePosition`：
  - 检查并清除 `m_iEFlags` 的 `EFL_DIRTY_ABSTRANSFORM`（当前 2019 源码定义为 `1<<11`，与辅助函数 `param_1+0xd4 >> 0xb` 一致）；
  - 2019 `CalcAbsolutePosition` 大小 432 字节，2023 辅助函数 450 字节；
  - 邻近的 `0x101fd960` 已通过 overlay 确认为 `CBaseEntity::SetAbsOrigin`。
- `FUN_1016ce50` 反编译为 `entindex()`（`(handle - base) >> 4`）。
- `CItemCash` 新字段：`m_nCashAmount` 位于 `this+0x9c8`（在 64 字节 buffer 之后、`m_nCashPickupAnimTryType` 之前）。
  - 2023 `Spawn` 用 `m_nCashAmount >= sv_dz_cash_mega_bundle_size.GetInt()` 选择
    `models/props_survival/cash/prop_cash_stack_block.mdl`，否则使用普通 `prop_cash_stack.mdl`。
  - 当前构造函数把新字段初始化为 1；正常现金路径的 2023 `AddAccount` 需要 `1 * bundleSize`，若未初始化会变成 0，故该默认值由正常路径行为强制得出。
- 2023 `sv_dz_cash_mega_bundle_size`：
  - 名称字符串 VA `0x108fe244`；构造调用点在 `RVA 0x2e5fb` 附近，`push` 序列得到默认值 `"13"`、flags `0x00082000`、帮助文本 `"Size of a mega cash bundle"`；
  - 与 `sv_dz_cash_bundle_size`（默认 `"50"`、同一组 flags、帮助 `"Size of a cash bundle"`）同组。

## 二、2023 行为映射

### MyTouch

- 原有的 `pGetter->EmitSound( "Survival.ItemPickup" )` 保留。
- 新增：当 `sv_dz_cash_mega_bundle_size.GetInt() <= m_nCashAmount`：
  - 依次 `pGetter->EmitSound( "Survival.GrabMoneyFromBag" )`、`"Survival.DestroyMoneyBag"`、`"tr.Popup"`；
  - 若实体带 `EFL_DIRTY_ABSTRANSFORM`，调用 `CalcAbsolutePosition()`；
  - `DispatchParticleEffect( "tr.Popup", GetAbsOrigin(), QAngle( 0, 0, 0 ) )`。
- `AddAccount` 由旧的 `sv_dz_cash_bundle_size.GetInt()` 改为
  `m_nCashAmount * sv_dz_cash_bundle_size.GetInt()`。
- 拾取动画分支：若 `pActiveWep` 存在但不是 `CFists`，创建并触发
  `item_pickup_slerp` 事件：
  - `"userid"` = `pGetter->GetUserID()`
  - `"index"` = 现金物品自身 `entindex()`（汇编 `0x10581df0 MOV ECX,EDI`、`EDI` 在函数开头等于 `this`，随后 `CALL entindex`）
  - `"behavior"` = 2
  - 若为 `CFists`，仍调用原 `PlayUninterruptableActivity( ACT_VM_PICKUP )` 并返回。

### Spawn / Precache / UTIL_SpawnPhysicalCash

- `CItemCash::Spawn`：按 `m_nCashAmount >= megaSize` 在普通/block 模型间切换。
- `CItemCash::Precache`：预缓存普通模型与 block 模型；不新增 mega 音效/粒子预缓存（2023 的 `Precache` 只引用 `Survival.ItemPickup`、`money_burst_single` 及两种模型）。
- `CashSpawnType_t` 新增值 2（本次命名为 `CASH_SPAWN_MEGA_BUNDLE`）。
- `UTIL_SpawnPhysicalCash`：
  - 新增 `sv_dz_cash_mega_bundle_size` 读取与 mega 打包；
  - 仅当 `spawnType == CASH_SPAWN_MEGA_BUNDLE` 且剩余堆叠数 `>= megaSize` 时，一次生成一个 `m_nCashAmount = megaSize` 的实体并扣减 `megaSize` 个堆叠；否则每次生成 1 个堆叠（`m_nCashAmount = 1`）；
  - 增加 `nMegaBundleSize > 0` 保护，避免 2023 代码在 mega 参数为 0 时可能出现的零步长循环；
  - 在 `Spawn()` 后、`DispatchParticleEffect( PARTICLE_CASH_BURST_SINGLE, ... )` 前，按 `EFL_DIRTY_ABSTRANSFORM` 调用 `CalcAbsolutePosition()`。

## 三、构建与运行时验证

- 构建：`server_win64.vcxproj`、`Configuration=Release`、`Platform=x64`、`v143`、SDK `10.0.19041.0`，`SERVER_EXIT=0`；`item_cash.cpp`、`cs_player.cpp` 被重编；构建日志 0 个 error。
- 新 `server.dll`：13,128,192 字节，SHA-256
  `e71323e78d7412f27db9913f1812f7dd21f771034ca7e3bca14482c77f5b74e3`。
- 旧 `server.dll`（`6d241ff1...`）已备份为 `csgo\bin\x64\server.dll.bak_preV7Cash_20261215`。
- 新字符串在构建产物中存在：`sv_dz_cash_mega_bundle_size`、`prop_cash_stack_block.mdl`、`item_pickup_slerp`、`Survival.GrabMoneyFromBag`、`Survival.DestroyMoneyBag`、`tr.Popup`。
- 专用服务器 RCON 回显：
  - `"sv_dz_cash_mega_bundle_size" = "13" game replicated - Size of a mega cash bundle`
  - `"sv_dz_cash_bundle_size" = "50" game replicated - Size of a cash bundle`
- 本地 `de_dust2` 40 秒进图存活，`Engine Error` 0、`Late precache` 0，无 csgo 崩溃事件；未出现本次新增模型/音效缺失告警。
- 未能完成 `ent_create item_cash`/`listmodels` 的运行时模型验证（RCON 认证在后续查询失败，`listmodels_after_entcreate.txt` 仅含错误），因此不将模型预缓存视为运行时已验证。

## 四、边界

- 2023 中把 `spawnType` 设为 2 的调用方（解压 `FUN_10565200` 中的 `paradrop_cash` 路径）尚未回填；当前源码现有 `UTIL_SpawnPhysicalCash` 调用仍全部使用默认值/1，故 mega bundle 分支和 `m_nCashAmount > 1` 目前休眠。
- 未实际触发 Danger Zone 现金拾取，因此 `Survival.GrabMoneyFromBag`、`tr.Popup`、`item_pickup_slerp` 与 block 模型的游戏内行为未做运行时验证。
- 2019/2023 的 `CItemCash` 构造器未直接反编译；`m_nCashAmount = 1` 由 2023 `MyTouch`/`Spawn` 的正常路径行为反推。
- 本次仅构建 server；新增字段/枚举位于 `#ifdef GAME_DLL`，客户端源码不引用，后续完整客户端构建仍应回归。
- 官方安装、VPK、`vmtcache.txt` 未改；无残留游戏进程。
- 目标“23版x64源码层补齐”仍未完成，保持 active。

## 五、产物

- `work\src_backfill\v7_item_cash.cpp.patch`、`v7_item_cash.h.patch`、`v7_cs_player.cpp.patch`
- `work\src_backfill\item_cash.cpp.origV7`、`item_cash.h.origV7`、`cs_player.cpp.origV7`
- `work\x64test\v7_cash\server.dll`、`server.pdb`、`server_build.log`
- `work\x64test\v7_cash\rcon_mega_convar.txt`、`rcon_bundle_convar.txt`
- `work\x64test\v7_cash\client_console_v7_local_20261215.log`
- `work\x64test\v7_cash\v7_cash_evidence.txt`
