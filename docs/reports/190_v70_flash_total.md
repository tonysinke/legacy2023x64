# 190 · V70：`EnemiesFlashed` 合计 producer 与 Save key 备注

- 日期：2026-12-16
- 关联：报告 187（MatchStats 合计）、报告 182（V4 Save schema）
- 状态：**`ScoreBlindEnemy` 每次致盲敌人时同时递增 `m_iMatchStats_EnemiesFlashed_Total` 并同步 QMM；`FlashCount`/`FlashSuccesses` 等新合计 producer 仍未实现。**

## 改动

`cs_gamerules.cpp` 的 `CCSGameRules::ScoreBlindEnemy`：

```cpp
pPlayer->m_iMatchStats_EnemiesFlashed.GetForModify( nRound ) ++;
pPlayer->m_iMatchStats_EnemiesFlashed_Total ++;
...
pQMM->m_iMatchStats_EnemiesFlashed_Total = pPlayer->m_iMatchStats_EnemiesFlashed_Total;
```

补丁：`work\src_backfill\v70_v4_flash_total.patch`。

## 验证

- v143 server 构建：`MSBUILD_EXIT=0`，0 error。
- 新 `server.dll`：13,159,424 字节，SHA-256
  `71a4af5008f6417c2c8ee7825e7fea62bea8bd5dcf4ec8e64faa53e0c7f5cf04`。
- 本地 `de_dust2` 40 秒存活；`Host_NewGame`=2、`Engine Error`=0、`Unable to localize`=0；
  `PrecacheScriptSound`=3、`Failed to load models`=2、`multiply defined`=1。

## 附注：报告 182 的 Save key 列表补遗

解析 2023 Save 反编译中的 `&DAT_` 字符串引用后，发现报告 182 的列表漏了经 DAT 引用的 key：
`mvps`、`cash`、`Team`、`item`、`map` 等；`LoadRoundDataInformation` 当前已读取 `mvps`/`cash`，因此无需删除。
后续实现 2023 Save 时需以“字符串 + DAT 引用”完整清单为准。

## 边界

- 未做致盲运行时验证；`FlashCount`/`FlashSuccesses`/Utility* /1v1/1v2/Entry 的 producer 仍未实现；
  child client/UI 与 Save 仍未处理。
