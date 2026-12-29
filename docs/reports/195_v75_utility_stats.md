# 195 · V75：UtilityCount/UtilitySuccesses/UtilityEnemies producer

- 日期：2026-12-16
- 关联：报告 187/188/189（新 MatchStats 合计字段）
- 状态：**在 `CCSGameRules::RadiusDamage` 中按 HE 手雷爆炸统计三项 utility 合计并同步 QMM；molotov/incendiary 等其他 utility 尚未覆盖。**

## 2023 证据

- 2023 `FUN_1042A440` 为 utility 合计记录函数：
  - 被 `0x104CB830`（HE 手雷 detonate 路径）调用；
  - `param_1 + 0x22FC`（`UtilityCount`）+1；
  - `param_2 > 0` 时 `+0x2300`（`UtilitySuccesses`）+1，`+0x2304`（`UtilityEnemies`）+= param_2；
  - 同步内部统计数据。
- 本轮在对应源路径 `CCSGameRules::RadiusDamage` 中实现相同语义：
  - 新增 `numberOfEnemyPlayersDamagedByThisGrenade`；
  - 在 `isGrenade`（`CHEGrenadeProjectile`）且敌人实际受伤时累加；
  - 循环结束后对每个 HE 爆炸执行：
    - `UtilityCount++`；
    - 有敌人受伤时 `UtilitySuccesses++`、`UtilityEnemies += count`；
    - 同步 QMM 三项合计。

补丁：`work\src_backfill\v75_v4_utility_stats.patch`。

## 验证

- v143 server 构建：`MSBUILD_EXIT=0`，0 error。
- 新 `server.dll`：13,160,448 字节，SHA-256
  `e7f435b4880776ef0b25d217eb13dcbcbf0f025fb93906b7ce6862f3ab3b8402`。
- 本地 `de_dust2` 40 秒存活；`server.dll`/`client_panorama.dll` 已加载；
  `Host_NewGame`=2、`Engine Error`=0、`Unable to localize`=0；
  `PrecacheScriptSound`=3、`Failed to load models`=2、`multiply defined`=1。

## 边界

- 仅 `isGrenade`（`CHEGrenadeProjectile`）路径计数；molotov/incendiary 等其他 utility 的 2023 统计路径尚未对齐。
- 未做实际 HE 爆炸运行时数值验证；`1v1*`/`1v2*`/`Entry*` producer 仍未实现。
