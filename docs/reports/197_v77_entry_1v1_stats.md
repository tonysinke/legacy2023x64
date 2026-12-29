# 197 · V77：Entry / 1v1 / 1v2 合计 producer

- 日期：2026-12-16
- 关联：报告 187/188/189（新合计字段）
- 状态：**在 `CCSGameRules::PlayerKilled` 末尾按 2023 的队伍存活/死亡计数补充 Entry / 1v1 / 1v2 合计并同步 QMM；未做运行时统计验证。**

## 2023 证据

反编译 2023 `PlayerKilled` 类函数（`0x104134C0`）末尾（约 `0x1041448E`–`0x10414520`）：

- 由辅助函数 `FUN_10439490` 生成每队 6 个 int 的计数结构（每队 stride 0x18）：
  - 偏移 +4：存活玩家数（vfunc 0x118 为真）；
  - 偏移 +8：非存活玩家数（vfunc 0x118 为假）。
- 当 `victim != attacker`、不同队、victim 队死亡数 ==1 且 attacker 队死亡数 ==0 时：
  - victim/attacker `EntryCount++`；
  - attacker `EntryWins++`。
- 当 victim 队存活数 ==0 且 attacker 队存活数 <3 时：
  - attacker 队存活 2：victim `1v2Count++`；
  - attacker 队存活 1：victim `1v1Count++`；
  - attacker 本回合击杀 ==1：`1v1Wins++`、`1v1Count++`；
  - attacker 本回合击杀 >1：`1v2Wins++`、`1v2Count++`。
- 随后同步各玩家 QMM 字段（`0x758/0x75c/0x760/0x764/0x768/0x76c`）。

## 改动

在 `cs_gamerules.cpp` 的 `CCSGameRules::PlayerKilled` 末尾加入：

- 遍历玩家统计每队 `IsAlive()` 存活数与死亡数；
- 按上述条件更新：
  - `m_iMatchStats_EntryCount_Total` / `EntryWins_Total`
  - `m_iMatchStats_1v1Count_Total` / `1v1Wins_Total`
  - `m_iMatchStats_1v2Count_Total` / `1v2Wins_Total`
- 对 victim/attacker 同步 QMM 对应 6 个字段。

补丁：`work\src_backfill\v77_v4_entry_1v1_stats.patch`。

## 验证

- v143 server 构建：`MSBUILD_EXIT=0`，0 error。
- 新 `server.dll`：13,160,960 字节，SHA-256
  `3904bde0f988d09865578fca92027beab6bfacdade9b094bab34a864b6f01e11`。
- 本地 `de_dust2` 40 秒存活；`server.dll`/`client_panorama.dll` 已加载；
  `Host_NewGame`=2、`Engine Error`=0、`Unable to localize`=0；
  `PrecacheScriptSound`=3、`Failed to load models`=2、`multiply defined`=1、`Too many proxies`=0。

## 边界

- 2023 辅助函数对非存活玩家的细分类（+0x0c/+0x10/+0x14）未完全复现；本轮用 `IsAlive()` 近似存活/死亡计数。
- 未做 1v1/1v2/Entry 运行时验证；QMM 写入仅对存在 QMM entry 的玩家生效。
