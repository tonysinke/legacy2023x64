# 220 · V99：重建 `SaveRoundDataInformation`

- 日期：2026-12-16
- 关联：报告 163–171（V4 Load）、报告 208（CCSMatch 访问器）
- 状态：**按现有 Load key 与 2023 备份格式重建 `CCSGameRules::SaveRoundDataInformation`；server/client 均编译通过。**

## 实现范围

- 文件格式：根 `SaveFile`，`timestamp`、`team1`、`team2`、`map`、`round`；
- 分数：`FirstHalfScore`/`SecondHalfScore`/`OvertimeScore`（按切边映射 team1/team2）及 `OvertimeID`；
- History：连续败场、额外账户、LoserBonus、LoserMostRecentTeam（`CT`/`T`）、HostageSpawnIndices；
- 数组：`RoundResults`、`PlayersAliveT`、`PlayersAliveCT`（全部 30 轮）；
- 超时：`Timeouts/team1|team2`、`Timeouts/technical/team1|team2`（按切边映射）；
- 玩家：按 `PlayersOnTeam%d/%u` 保存 `name`、kills/assists/deaths/mvps/score/cash、enemy 系列（含 enemy2Ks）、enemyDamageDealt、firstKs/clutchKs、武器击杀、roundsWon、armor/helmet/heavyassaultsuit/exojump/defusekit、`Items`（重复 `item` 子键，与既有备份格式一致）、12 组 per-round MatchStats、全部 MatchStats Totals、WeaponPurchases、ItemCooldown；
- `Coaches/%u` 保存教练队伍；
- 文件名：使用 `szFilenameOverride` 或 `mp_backup_round_file_pattern` + 2023 token（prefix/date/time/round/score/team/map），成功后更新 `mp_backup_round_file_last`；调用 `KeyValues::SaveToFile`。

补丁：`work\src_backfill\v99_v4_save_rebuild.patch`（约 295 行 diff）。

## 验证

- v143 server/client_panorama 构建均 `MSBUILD_EXIT=0`。
- 新 `server.dll`：13,179,904 字节，SHA-256
  `457d37009f5e5b02ffac60a74da9d5d7622b2192f6934547d25e4ac7d17b27f2`；
- 新 `client_panorama.dll`：24,854,528 字节，SHA-256
  `5ac8b2e0fa63db4c689a21867729d722492d621890cb9f19986e51ba038fae3c`。
- 本地 `de_dust2` 40 秒与 70 秒运行均存活；`Host_NewGame`=2、`Engine Error`=0、`Unable to localize`=0；
  `PrecacheScriptSound`=3、`Failed to load models`=2、`multiply defined`=1、
  `Too many proxies`=0；`Failed to write`=0。
- 专用服务器 RCON 验证：`srcds_x64` + 2 个 `bot_add` 后执行 `mp_warmup_end`、`mp_restartgame 1`，
  写出 `v99sv_round0.txt`（2162 字节，根 `SaveFile`，`map` = `de_dust2`）；
  `mp_backup_restore_load_file v99sv_round0.txt` 返回 “Loaded server checkpoint ...”，服务器保持存活。

## 边界

- 已用专用服务器完成空队伍 Save/Load 回环；另用专用服务器 + 真实人类客户端生成 `v99h_round0.txt`（玩家段与官方 round0 备份一致，无武器时无 `Items` 键），并在 V100 加入 Load 防护后成功回环；尚未在人类玩家持完整武器/护甲时做 Save→Load 验证；
- 未保存 QMM 玩家数据循环（Load 当前也不读取该部分）；
- `SaveRoundDataInformation` 的 2023 文件格式/字段已对齐现有历史备份样本。
