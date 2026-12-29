# 202 · V82：Entry/1v1/1v2 统计增加热身过滤

- 日期：2026-12-16
- 关联：报告 197/201
- 状态：**Entry/1v1/1v2 producer 增加 `!IsWarmupPeriod()` 条件，避免热身期污染MatchStats 合计。**

## 改动

在 `PlayerKilled` 的 Entry/1v1/1v2 块条件前增加 `!IsWarmupPeriod()`，与现有 enemy kill 等 MatchStats 统计的热身过滤一致。

补丁：`work\src_backfill\v82_v4_entry_warmup_guard.patch`。

## 验证

- v143 server 构建：`MSBUILD_EXIT=0`，0 error。
- 新 `server.dll`：13,160,960 字节，SHA-256
  `29f8a0f5e373fce39a9506b345f686d0013d6b902290abb317082aa0211d29e0`。
- 本地 `de_dust2` 40 秒存活；`Host_NewGame`=2、`Engine Error`=0、`Unable to localize`=0；
  `PrecacheScriptSound`=3、`Failed to load models`=2、`multiply defined`=1、
  `Too many proxies`=0。

## 边界

- 未做热身/正式比赛运行时的统计验证。
