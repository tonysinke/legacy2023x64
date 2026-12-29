# 186 · V66：V4 `enemy2Ks` 统计字段、QMM 与 round backup Load

- 日期：2026-12-16
- 关联：报告 183/184/185（V4 Load 部分回填）、报告 95（V4 差异）
- 状态：**已新增 `m_iEnemy2Ks` 并在服务端跟踪/重置、写入 QMM 数据、从 round backup 的 `enemy2Ks` 键恢复；client 网络数组/UI 与 Save 侧尚未处理。**

## 一、2023 证据

- 2023 `SaveRoundDataInformation`（`0x10433B30`）的玩家 key schema 包含 `enemy2Ks`；
- 2023 `LoadRoundDataInformation`（`0x1042F690`）读取 `enemy2Ks` 并恢复玩家统计；
- 2019 源码已有 `m_iEnemyKills`/`m_iEnemy3Ks`/`4Ks`/`5Ks` 等，但没有 `m_iEnemy2Ks`。

## 二、改动

1. `cs_player.h`：
   - 增加 `int m_iEnemy2Ks;`；
   - 增加 `SetEnemy2Ks`/`GetEnemy2Ks`。
2. `cs_player.cpp`：
   - 构造/重置处清零 `m_iEnemy2Ks`；
   - `IncrementFragCount` 的 round kill 追踪：
     - 第 2 杀：`++m_iEnemy2Ks`；
     - 第 3 杀：`--m_iEnemy2Ks` 并 `++m_iEnemy3Ks`；
     - 4K/5K 逻辑保持原样；
   - QMM 数据 `CQMMPlayerData_t::m_numEnemy2Ks` 在 `Restore`/写回 QMM 时同步。
3. `cs_gamerules.h`：`CQMMPlayerData_t` 增加 `m_numEnemy2Ks`。
4. `cs_gamerules.cpp`：
   - `QueuedMatchmakingPlayersDataFindOrCreate` 写入 `m_numEnemy2Ks`；
   - `LoadRoundDataInformation` 读取 `enemy2Ks` 并调用 `SetEnemy2Ks`。

补丁：`work\src_backfill\v66_v4_enemy2ks.patch`。

## 三、构建与验证

- v143 server 构建：`MSBUILD_EXIT=0`，0 个 error；共享头/玩家源码重编。
- 新 `server.dll`：13,158,400 字节，SHA-256
  `1a28b3c4a6394b1fc711c1cc6ce954e7504e7fec4ceffeda5c2c0b14a7241a15`。
- 上一版 V65 `server.dll`（SHA `05dfd1b6...`）已备份为
  `csgo\bin\x64\server.dll.bak_preV66Enemy2Ks_20261216`。
- 本地 `de_dust2` 40 秒：
  - 进程存活，模块列表加载 `d:\csgo_x64test_dsh\csgo\bin\x64\server.dll`；
  - `Host_NewGame` 2、`Engine Error` 0、`Unable to localize` 0、`PNG load error` 0；
  - `PrecacheScriptSound` 3、`Failed to load models` 2、`multiply defined` 1。

## 四、边界

- 未实际打两杀/三杀回合验证 2K 计数与 3K 转换；未加载含 `enemy2Ks` 的 round backup 验证 Load。
- 未给 `CCSPlayerResource`/客户端 `C_CSPlayerResource` 增加 2K 网络数组，也未修改 matchstats UI；本轮仅服务端玩家统计/QMM/backup 层。
- `SaveRoundDataInformation` 仍为空；本轮未实现保存侧写出。
- 仅重建/部署 server；资源层未改。目标保持 active。

## 五、产物

- `work\src_backfill\v66_v4_enemy2ks.patch`
- `work\src_backfill\cs_player.h.origV66`、`cs_player.cpp.origV66`、`cs_gamerules.h.origV66`、`cs_gamerules.cpp.origV66`
- `work\x64test\v66_v4_enemy2ks\server.dll`、`server_build.log`
- `work\x64test\v66_v4_enemy2ks\client_console_v66_local_20261216.log`
- `work\x64test\v66_v4_enemy2ks\v66_v4_enemy2ks_evidence.txt`
