# 221 · V100：Load 缺失 `Items` 时的空指针防护

- 日期：2026-12-16
- 关联：报告 163–171（V4 Load）、报告 220（V99 Save 重建）
- 状态：**`LoadRoundDataInformation` 在读取玩家 `Items` 前增加空键判断；避免 round0 / 空装备备份缺失 `Items` 时 `FindKey("Items")->GetFirstValue()` 解引用空指针。**

## 依据与问题

- 官方既有 `backup_round00.txt` 的玩家段没有 `Items` 键（玩家处于刚加入/空装备状态），格式与本轮 V99 生成的 `v99h_round0.txt` 一致；
- 原 Load 直接执行 `kvPlayerData->FindKey("Items")->GetFirstValue()`，缺失时将崩溃。

## 改动

`cs_gamerules.cpp`：仅在 `FindKey("Items")` 返回非空时遍历 `Items` 子键并 `GiveNamedItem`。

补丁：`work\src_backfill\v100_v4_load_items_guard.patch`。

## 验证

- v143 server/client_panorama 构建均 `MSBUILD_EXIT=0`。
- 新 `server.dll`：13,179,904 字节，SHA-256
  `0c91960d9c4c7a200ef67c5c83ff7004abba5ea374fd577fa281d098d1115e9c`；
- 新 `client_panorama.dll`：24,854,528 字节，SHA-256
  `3d989d059570d8b56601649cfc2b747cfc865f38c4085729d1666e2b5ddf2f42`。
- 专用服务器 + 真实人类客户端验证：`join team 2` 后，在 `mp_maxrounds 30` 下执行
  `mp_backup_restore_load_file v99h_round0.txt`（该文件无 `Items` 键），成功返回
  “Loaded server checkpoint ...”，服务器保持存活。
- 同轮 V99 Save 人工检查：真实人类玩家生成 `v99h_round0.txt`，根 `SaveFile`、`map`=`de_dust2`、
  `PlayersOnTeam2/13371337` 下包含 `name`、统计、`MatchStats`、`WeaponPurchases`/`ItemCooldown`；
  无武器时无 `Items` 键，与既有官方 round0 备份一致。

## 边界

- `Items` 存在但为空时仍会正常进入空循环（无崩溃、无物品恢复）；
- 尚未在真实人类玩家拥有完整武器/装备的情况下做 Save→Load 的物品与护甲回环验证。
