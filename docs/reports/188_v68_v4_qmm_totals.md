# 188 · V68：V4 新增 MatchStats 合计的 QMM 同步

- 日期：2026-12-16
- 关联：报告 187（V67 合计字段与 Load）
- 状态：**已给 `CQMMPlayerData_t` 增加 11 个新合计字段，并在 QMM 创建/恢复时同步；producer 仍待实现。**

## 改动

对以下 11 个合计字段补齐 QMM 存储：
`UtilityCount`、`UtilitySuccesses`、`UtilityEnemies`、`FlashCount`、`FlashSuccesses`、
`1v1Count`、`1v1Wins`、`1v2Count`、`1v2Wins`、`EntryCount`、`EntryWins`。

- `cs_gamerules.h`：`CQMMPlayerData_t` 增加对应 `m_iMatchStats_*_Total` 字段。
- `cs_gamerules.cpp`：`QueuedMatchmakingPlayersDataFindOrCreate` 从玩家复制这些合计。
- `cs_player.cpp`：从 QMM `Restore` 时恢复这些合计。

补丁：`work\src_backfill\v68_v4_qmm_totals.patch`。

## 验证

- v143 server 构建：`MSBUILD_EXIT=0`，0 error。
- 新 `server.dll`：13,159,424 字节，SHA-256
  `a85473fff16258036da15478f19d359f87cbba7ab19a418978faf35ff82cebbb`。
- 本地 `de_dust2` 40 秒存活；`Host_NewGame`=2、`Engine Error`=0、`Unable to localize`=0；
  `PrecacheScriptSound`=3、`Failed to load models`=2、`multiply defined`=1。

## 边界

- 未做 QMM 运行时验证；新增合计的统计自增逻辑、client/UI 与 Save 仍未实现。
