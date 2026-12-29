# 189 · V69：V4 新增 MatchStats 合计的 QMM 写回

- 日期：2026-12-16
- 关联：报告 187/188
- 状态：**已在玩家 QMM 写回路径补上 11 个新 MatchStats 合计字段；统计自增 producer、client/UI 与 Save 仍未实现。**

## 改动

`cs_player.cpp` 的 QMM 写回块新增：
`m_iMatchStats_{UtilityCount,UtilitySuccesses,UtilityEnemies,FlashCount,FlashSuccesses,1v1Count,1v1Wins,1v2Count,1v2Wins,EntryCount,EntryWins}_Total`。

补丁：`work\src_backfill\v69_v4_qmm_totals_write.patch`。

## 验证

- v143 server 构建：`MSBUILD_EXIT=0`，0 error。
- 新 `server.dll`：13,159,424 字节，SHA-256
  `b8ae03f957b6ece8d1c720aa21c9892efc64ff7bc5668e5b27a1cccb5b05ced9`。
- 本地 `de_dust2` 40 秒存活；`Host_NewGame`=2、`Engine Error`=0、`Unable to localize`=0；
  `PrecacheScriptSound`=3、`Failed to load models`=2、`multiply defined`=1。

## 边界

- 未做 QMM 运行时验证；新增合计当前仍只可能来自 backup Load，尚无游戏内自增逻辑。
