# 183 · V63：V4 `LoadRoundDataInformation` 部分回填（team1/team2 timeouts 与 LoserMostRecentTeam）

- 日期：2026-12-16
- 关联：报告 95（V4 差异）、报告 182（2023 Save 定位与 key schema）
- 状态：**已回填 `Timeouts/team1`/`team2`（含旧 key 回退）与 `History/LoserMostRecentTeam` 的读取和结构字段；V4 的其余新 stats、technical timeouts 与 Save 重建尚未完成。**

## 一、2023 证据

- `LoadRoundDataInformation` 的 timeouts 段（2023 VA `0x1042f690`）在未切边/切边两种情况下，把 `Timeouts/team1`、`Timeouts/team2` 映射到
  `CGameRules + 0x24c/0x250` 两个 timeout 字段：
  - `bAreTeamsPlayingSwitchedSides == false`：`team2` → Terrorist、`team1` → CT；
  - `bAreTeamsPlayingSwitchedSides == true`：`team1` → Terrorist、`team2` → CT。
- `History/LoserMostRecentTeam` 读取字符串：首字符 `C` → `3 (TEAM_CT)`，`T` → `2 (TEAM_TERRORIST)`；`bResetPlayerAccounts` 或无法识别时为 0。
- 2023 Save（`0x10433b30`）写出对应 key；当前 2019 源码 Save 仍为空 stub。

## 二、改动

1. `cs_gamerules.h`：新增 `int m_iLoserMostRecentTeam;`（位于 `m_iLoserBonus` 后）。
2. `cs_gamerules.cpp` 的 `Reset`：`m_iLoserMostRecentTeam = 0;`。
3. `LoadRoundDataInformation`：
   - 读取 `History/LoserMostRecentTeam` 并写入新字段（`!bResetPlayerAccounts` 时，`C`/`T` 首字符映射为 CT/Terrorist）；
   - timeouts 优先读取 `Timeouts/team1`/`team2`，按 `bAreTeamsPlayingSwitchedSides` 正确映射到
     `m_nTerroristTimeOuts`/`m_nCTTimeOuts`；
   - 若 `team1`/`team2` 均不存在（旧备份），回退到原来的 `Timeouts/Terrorist`/`Timeouts/CT`。

补丁：`work\src_backfill\v63_v4_partial_load.patch`。

## 三、构建与验证

- v143 server 构建：`MSBUILD_EXIT=0`，0 个 error；共享头改动导致 `cs_gamerules.cpp` 及其依赖重编。
- 新 `server.dll`：13,157,888 字节，SHA-256
  `4e80df4db60b233b8e6dfc78737a2494f69caa0e7fc4e24670d1c8f3c9a6cba4`。
- 上一版 V62 `server.dll`（13,157,376 字节，SHA `46b1b81d...`）已备份为
  `csgo\bin\x64\server.dll.bak_preV63V4PartialLoad_20261216`。
- 本地 `de_dust2` 40 秒：
  - 进程存活，模块列表加载 `d:\csgo_x64test_dsh\csgo\bin\x64\server.dll`；
  - `Host_NewGame` 2、`Engine Error` 0、`Unable to localize` 0、`PNG load error` 0；
  - `PrecacheScriptSound` 3、`Failed to load models` 2、`multiply defined` 1。

## 四、边界

- 未实际加载 2019 或 2023 的 round backup 文件进行验证；新字段目前仅完成 schema/读取。
- `Timeouts/technical/team1`/`team2`、`Coaches/%u`、`enemy2Ks`、`exojump`、UtilityCount/UtilitySuccesses/UtilityEnemies/FlashCount/FlashSuccesses/1v1*/1v2*/Entry* 等 2023 新 key 尚未回填（需要先补对应结构字段）。
- `SaveRoundDataInformation` 仍为空 stub，无法从本源码生成完整 backup；报告 182 已定位 2023 Save 并提取 key schema。
- 仅重建/部署 server；资源层未改。目标保持 active。

## 五、产物

- `work\src_backfill\v63_v4_partial_load.patch`
- `work\src_backfill\cs_gamerules.cpp.origV63`、`cs_gamerules.h.origV63`
- `work\x64test\v63_v4_partial_load\server.dll`、`server_build.log`
- `work\x64test\v63_v4_partial_load\client_console_v63_local_20261216.log`
- `work\x64test\v63_v4_partial_load\v63_v4_partial_load_evidence.txt`
