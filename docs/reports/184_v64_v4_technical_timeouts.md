# 184 · V64：V4 technical timeout 字段、Load 读取、重置与换边交换

- 日期：2026-12-16
- 关联：报告 183（V4 部分 Load）、报告 182（V4 Save 定位）
- 状态：**新增 `m_nTerroristTechnicalTimeOuts`/`m_nCTTechnicalTimeOuts`，从 `Timeouts/technical/team1`、`team2` 读取并正确映射；在 Reset 时按 `mp_technical_timeout_per_team` 初始化，换边时交换；Save 侧仍为空 stub。**

## 一、2023 证据

2023 `LoadRoundDataInformation`（`0x1042F690`）中：

- `Timeouts/technical/team1`、`Timeouts/technical/team2` 被读取为 32 位值；
- 未切边时：`team2` → `CGameRules + 0x30e8`，`team1` → `+0x30ec`；
- 切边时：`team1` → `+0x30e8`，`team2` → `+0x30ec`；
- 与普通 `Timeouts/team1`/`team2` 的映射方向一致，即 `+0x30e8` 为 Terrorist、`+0x30ec` 为 CT。

2019 源码已有 `mp_technical_timeout_per_team` ConVar（默认 0，`FCVAR_REPLICATED | FCVAR_GAMEDLL | FCVAR_RELEASE`），但没有对应的 per-team 计数字段；本轮回填该计数字段及 Load/重置/换边逻辑。

## 二、改动

修改 `cs_gamerules.h`：

```cpp
int m_nTerroristTechnicalTimeOuts;
int m_nCTTechnicalTimeOuts;
```

修改 `cs_gamerules.cpp`：

1. 两处 timeouts 重置逻辑（构造函数/Reset 与 CompleteReset）在重置普通 timeouts 后：
   ```cpp
   m_nTerroristTechnicalTimeOuts = mp_technical_timeout_per_team.GetInt();
   m_nCTTechnicalTimeOuts = mp_technical_timeout_per_team.GetInt();
   ```
2. 换边逻辑（`HandleSwapTeams` 附近）在普通 `m_nTerroristTimeOuts`/`m_nCTTimeOuts` 交换后，同时交换两个 technical timeout 字段。
3. `LoadRoundDataInformation` 在普通 timeout 读取后：
   - 读取 `Timeouts/technical/team1`/`team2`（缺省 0）；
   - 按 `bAreTeamsPlayingSwitchedSides` 映射到 Terrorist/CT，与 2023 反编译方向一致。

补丁：`work\src_backfill\v64_v4_technical_timeouts.patch`。

## 三、构建与验证

- v143 server 构建：`MSBUILD_EXIT=0`，0 个 error；共享头改动导致 `cs_gamerules.cpp` 及依赖重编。
- 新 `server.dll`：13,157,888 字节，SHA-256
  `b9f8bb667ab6ea4f6038959104cec235c3752ad34159272a2daae097b793c1ce`。
- 上一版 V63 `server.dll`（SHA `4e80df4d...`）已备份为
  `csgo\bin\x64\server.dll.bak_preV64TechnicalTimeouts_20261216`。
- 本地 `de_dust2` 40 秒：
  - 进程存活，模块列表加载 `d:\csgo_x64test_dsh\csgo\bin\x64\server.dll`；
  - `Host_NewGame` 2、`Engine Error` 0、`Unable to localize` 0、`PNG load error` 0；
  - `PrecacheScriptSound` 3、`Failed to load models` 2、`multiply defined` 1。

## 四、边界

- 未实际加载 round backup 验证 technical timeout 的读取；未验证 `mp_technical_timeout_per_team` 在 2023 中的初始化是否与本轮推断一致
  （本轮按 cvar 语义初始化；2023 Reset 代码未单独逐指令确认）。
- technical timeout 目前仅作为状态字段参与 Load/Reset/Swap；尚未接入技术暂停命令与 UI/网络复制。
- `SaveRoundDataInformation` 仍未重建，无法生成包含 `Timeouts/technical/*` 的 backup。
- 仅重建/部署 server；资源层未改。目标保持 active。

## 五、产物

- `work\src_backfill\v64_v4_technical_timeouts.patch`
- `work\src_backfill\cs_gamerules.cpp.origV64`、`cs_gamerules.h.origV64`
- `work\x64test\v64_v4_technical_timeouts\server.dll`、`server_build.log`
- `work\x64test\v64_v4_technical_timeouts\client_console_v64_local_20261216.log`
- `work\x64test\v64_v4_technical_timeouts\v64_v4_technical_timeouts_evidence.txt`
