# 198 · V78：补全 MatchStats 合计重置

- 日期：2026-12-16
- 关联：报告 187/188/189（新合计字段）、报告 196（代理上限）
- 状态：**在 `CCSGameRules::ResetMatchStatsTotals()` 中补上 11 个新合计字段的清零，避免跨局残留。**

## 改动

`cs_gamerules.cpp` 的 `ResetMatchStatsTotals` 新增清零：

`UtilityCount`、`UtilitySuccesses`、`UtilityEnemies`、`FlashCount`、`FlashSuccesses`、
`1v1Count`、`1v1Wins`、`1v2Count`、`1v2Wins`、`EntryCount`、`EntryWins`。

补丁：`work\src_backfill\v78_v4_matchstats_reset.patch`。

## 验证

- v143 server 构建：`MSBUILD_EXIT=0`，0 error。
- 新 `server.dll`：13,160,960 字节，SHA-256
  `57df76ab02837b15873c786d767e517aafb65e5afaf2a6e717de764fd2e67880`。
- 本地 `de_dust2` 40 秒存活；`server.dll`/`client_panorama.dll` 已加载；
  `Host_NewGame`=2、`Engine Error`=0、`Unable to localize`=0；
  `PrecacheScriptSound`=3、`Failed to load models`=2、`multiply defined`=1、
  `Too many proxies`=0。

## 附注（代理上限）

官方 2023 x86 `engine.dll` 的相同检查也为 `cmp ..., 0x40`（64），与当前源码
`CDatatableStack::MAX_PROXY_RESULTS = 64` 一致；因此 V76 的“追加 5 个 network array”方案不符合官方限制，
这些新合计更可能仅作为服务端/保存统计，而非通过 `DT_CSPlayerResource` 新增数组暴露。未再尝试新增数组。

## 边界

- 未做跨局重置运行时验证；未实现 SaveRoundDataInformation。
