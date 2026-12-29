# 128 · V7 Mega 分支激活：`SpawnItemFromLootList` 的 `item_cash_block` 掉落分支

- 日期：2026-12-15
- 关联：报告 127（V7 `CItemCash` 回填）、报告 99（V7 差异）
- 状态：**已回填 2023 `SpawnItemFromLootList` 中的 `item_cash_block` 分支，使 V7 的 `CASH_SPAWN_MEGA_BUNDLE`/`paradrop_cash` 路径可由 loot 列表触发。** 该函数的其他 2023 差异尚未回填。

## 一、2023 函数与分支证据

- 2023 函数：`CSurvivalGameRules::SpawnItemFromLootList`
  - 2023 `server.dll` VA `0x10565200`，大小 1012 字节；
  - 2019/overlay 对应 VA `0x107640f0`，大小 592 字节。
- 2023 反编译中，物品实体名比较顺序为：
  - `item_cash` → 当非直接发钱路径时，使用 `"lootbag"` + `spawnType=0` 调 `UTIL_SpawnPhysicalCash`；
  - `item_cash_block` → 使用 `"paradrop_cash"` + `spawnType=2` 调 `UTIL_SpawnPhysicalCash`。
- 当前 2019 函数只比较 `item_cash`，随后所有其他物品走 `SpawnItem`，因此会漏掉 `item_cash_block` 的 mega 掉落语义。
- 2023 该函数还包含（本轮未回填）：
  - 额外的参数/直接给玩家加现金的分支；
  - `prop_weapon_upgrade_exojump`、`prop_weapon_upgrade_chute` 特判；
  - 与 tablet/掉落列表位置相关的额外处理；
  - 函数签名存在一个额外的布尔/标志参数（当前 2019 调用方均为 6 参数）。

## 二、源码改动

修改文件：`src\game\shared\cstrike15\cs_gamerules_survival.cpp`

在 `SpawnItemFromLootList` 的 `item_cash` 分支后新增：

```cpp
else if ( !V_strcmp( pszEntityName, "item_cash_block" ) )
{
    // 2023: paratroop cash uses mega bundles; see UTIL_SpawnPhysicalCash spawnType 2 path.
    UTIL_SpawnPhysicalCash( vecTempPos, 0, nAmmo, "paradrop_cash", CASH_SPAWN_MEGA_BUNDLE, pOutputEnts );
}
```

- 使用报告 127 新增的 `CASH_SPAWN_MEGA_BUNDLE` 枚举值 2；
- `nAmmo` 保持与当前 `item_cash` 分支一致；
- `pOutputEnts` 保持与 2023 `UTIL_SpawnPhysicalCash` 调用一致。

## 三、构建与验证

- 构建：`server_win64.vcxproj`、`Configuration=Release`、`Platform=x64`、`v143`、SDK `10.0.19041.0`，`SERVER_EXIT=0`；构建日志 0 个 error；`cs_gamerules_survival.cpp` 被重编。
- 新 `server.dll`：13,128,192 字节，SHA-256
  `de482a84239b56127676b54c2814a6de533015f6566120122b8e5ac60edcfab7`。
- 上一版 V7 `server.dll`（`e71323e7...`）已备份为
  `csgo\bin\x64\server.dll.bak_preV7Activation_20261215`。
- 新字符串在构建产物中存在：`item_cash_block`、`paradrop_cash`。
- 本地 `de_dust2` 40 秒进图存活；客户端日志 `Engine Error` 0、`Late precache` 0，无 csgo 崩溃事件；只保留此前已存在的 2 条模型加载失败与 2 条 sound script 预缓存失败。

## 四、边界

- 未实际进入 Danger Zone 并触发 loot 列表中的 `item_cash_block`，因此 `CASH_SPAWN_MEGA_BUNDLE` → block 模型 → mega 拾取音效的完整游戏内链路未做运行时验证；仅验证编译、字符串与启动回归。
- `SpawnItemFromLootList` 的其余 2023 差异（额外 bool/直接发钱、exojump/chute、tablet 处理）仍未回填；当前函数签名也仍为 2019 的 6 参数形式。
- V7 的 `MyTouch` mega 分支现在可通过 `item_cash_block` loot 分支触达，但具体地图/掉落数据是否包含该物品名未在本地 VPK 数据中确认（官方资源为 VPK 打包，文本目录未直接搜到）。
- 官方安装、VPK、`vmtcache.txt` 未改；无残留游戏进程。
- 目标“23版x64源码层补齐”仍未完成，保持 active。

## 五、产物

- `work\src_backfill\cs_gamerules_survival_item_cash_block.patch`
- `work\src_backfill\cs_gamerules_survival.cpp.origV7Act`
- `work\x64test\v7_activation\server.dll`、`server.pdb`、`server_build.log`
- `work\x64test\v7_activation\client_console_v7act_local_20261215.log`
- `work\x64test\v7_activation\v7_activation_evidence.txt`
