# 194 · V74：按 2023 语义回填 FlashCount/FlashSuccesses/EnemiesFlashed 合计

- 日期：2026-12-16
- 关联：报告 190（V70 曾按每敌递增 EnemiesFlashed 合计）
- 状态：**确认 2023 在 `RadiusFlash` 末尾按“每次闪光”统一记录三项合计；已按此重建，撤回 V70 的逐敌递增。**

## 2023 证据

- `RadiusFlash`（2023 `0x104BD940`）末尾调用 `FUN_1042A390(attacker, count)`；
- `ScoreBlindEnemy`（`0x1042A4F0`）只递增每回合 `m_iMatchStats_EnemiesFlashed[round]`；
- `FUN_1042A390` 对 2023 玩家字段（由 Save 偏移映射）：
  - `+0x2308`（`MatchStats/Totals/FlashCount`）+1；
  - `count > 0` 时 `+0x230C`（`FlashSuccesses`）+1；
  - `+0x2310`（`EnemiesFlashed`）+= `count`；
  - 同步 QMM 偏移 `+0x74C/+0x750/+0x754`。
- `count` 来自 `pOutNumOpponentsEffected` 一类输出（即本次闪光影响的敌人数）。

## 改动

- `cs_gamerules.cpp`：删除 V70 在 `ScoreBlindEnemy` 中对 `m_iMatchStats_EnemiesFlashed_Total` 的递增和 QMM 写回。
- `flashbang_projectile.cpp`：`RadiusFlash` 半径循环之后、`DynamicLight` 之前新增：
  - 取 `ToCSPlayer(pevAttacker)` 与 `*pOutNumOpponentsEffected`；
  - `FlashCount_Total++`；
  - `EnemiesFlashed_Total += nOpponents`；
  - `nOpponents > 0` 时 `FlashSuccesses_Total++`；
  - 同步 QMM 三个合计字段。

补丁：`work\src_backfill\v74_v4_flash_totals_2023.patch`。

## 验证

- v143 server 构建：`MSBUILD_EXIT=0`，0 error。
- 新 `server.dll`：13,159,936 字节，SHA-256
  `807fd4776273bb4b531fa1817f1265303ea90e48f295f54f3e781897824c2ff6`。
- 本地 `de_dust2` 40 秒存活；`server.dll`/`client_panorama.dll` 已加载；
  `Host_NewGame`=2、`Engine Error`=0、`Unable to localize`=0；
  `PrecacheScriptSound`=3、`Failed to load models`=2、`multiply defined`=1。

## 边界

- 未做实际闪光弹运行时数值验证；`Utility*`/`1v1*`/`1v2*`/`Entry*` producer 仍未实现。
