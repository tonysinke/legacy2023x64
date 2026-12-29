# 187 · V67：V4 新增 MatchStats 合计字段与 Load

- 日期：2026-12-16
- 关联：报告 183–186（V4 部分回填）、报告 182（Save key schema）
- 状态：**已新增 11 个 2023 MatchStats 合计字段并在 Load 读取；服务端 producer/QMM/client 网络与 Save 未处理。**

## 改动

- `cs_player.h` 新增合计字段：
  `UtilityCount`、`UtilitySuccesses`、`UtilityEnemies`、`FlashCount`、`FlashSuccesses`、`1v1Count`、`1v1Wins`、`1v2Count`、`1v2Wins`、`EntryCount`、`EntryWins`（均为 `m_iMatchStats_*_Total`）。
- `cs_player.cpp` 在构造与重置处清零这些字段。
- `cs_gamerules.cpp` 的 `LoadRoundDataInformation` 读取：
  `MatchStats/Totals/{UtilityCount,UtilitySuccesses,UtilityEnemies,FlashCount,FlashSuccesses,1v1Count,1v1Wins,1v2Count,1v2Wins,EntryCount,EntryWins}`。
- 已有 `EnemiesFlashed` 字段/读取此次确认已存在于 2019 源码，未重复添加。

补丁：`work\src_backfill\v67_v4_matchstats_totals.patch`。

## 验证

- v143 server 构建：`MSBUILD_EXIT=0`，0 error。
- 新 `server.dll`：13,159,424 字节，SHA-256
  `f458595f1415c34ffc812885bda608bf237643d40adeabac116bdaaaf427f615`。
- 本地 `de_dust2` 40 秒存活，`server.dll` 已加载；`Host_NewGame`=2、`Engine Error`=0、
  `Unable to localize`=0、`PNG load error`=0；`PrecacheScriptSound`=3、`Failed to load models`=2、
  `multiply defined`=1。

## 边界

- 仅新增服务端字段与 Load；尚未实现 2023 的统计自增逻辑、QMM 同步、client/UI 复制和 Save。
- 未实际加载含这些 key 的 round backup；目标保持 active。
