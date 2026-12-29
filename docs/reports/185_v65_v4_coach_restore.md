# 185 · V65：V4 `LoadRoundDataInformation` 的 `Coaches/%u` 恢复

- 日期：2026-12-16
- 关联：报告 183/184（V4 Load 部分回填）、报告 182（2023 Save key schema）
- 状态：**已在 Load 的玩家循环中识别 `Coaches/%u` 条目：没有 `PlayersOnTeam*` 时，将玩家加入观察者并恢复 `m_iCoachingTeam`，不再误报 missing player。Save 侧仍为空。**

## 一、2023 证据

- 2023 Save（`0x10433B30`）在遍历玩家时，对满足 `team == TEAM_SPECTATOR` 且 `m_iCoachingTeam != 0` 的玩家写入：
  `Coaches/<accountID> = iCoachingTeam`。
- 2023 Load（`0x1042F690`）在玩家数据查找失败分支读取 `Coaches/%u`：
  - 先调用类似 `HandleCommand_JoinTeam(TEAM_SPECTATOR)` / `HandleCommand_JoinClass()` 的流程；
  - 再读取该 coach 值写入玩家 `m_iCoachingTeam` 字段（反编译中的 `piVar5[0x326]`）。
- 2019 源码的 Load 在该分支只输出 `Server checkpoint has no information for player ...`，没有 coach 恢复。

## 二、改动

修改 `cs_gamerules.cpp` 的 `LoadRoundDataInformation` 玩家循环：

```cpp
if ( !kvPlayerData )
{
    KeyValues *kvCoachData = kvSaveFile->FindKey( CFmtStr( "Coaches/%u", steamIdHumanPlayer.GetAccountID() ), false );
    if ( kvCoachData )
    {
        int iCoachTeam = kvCoachData->GetInt();
        pPlayer->HandleCommand_JoinTeam( TEAM_SPECTATOR );
        pPlayer->HandleCommand_JoinClass();
        pPlayer->m_iCoachingTeam = iCoachTeam;
    }
    else
    {
        Warning( "Server checkpoint has no information for player %u: %s\n", ... );
    }
}
```

- 仅当既没有 `PlayersOnTeam%d/<account>` 也没有 `Coaches/<account>` 时才保留原警告；
- coach 的普通 team/class 初始化复用 `HandleCommand_JoinTeam(TEAM_SPECTATOR)` + `HandleCommand_JoinClass()`，随后设置 `m_iCoachingTeam`。

补丁：`work\src_backfill\v65_v4_coach_restore.patch`。

## 三、构建与验证

- v143 server 构建：`MSBUILD_EXIT=0`，0 个 error；`cs_gamerules.cpp` 重编。
- 新 `server.dll`：13,157,888 字节，SHA-256
  `05dfd1b67f867cb2e52cc82f04dbbf38ed03d1ad883b262923e0ad77e59c4a34`。
- 上一版 V64 `server.dll`（SHA `b9f8bb66...`）已备份为
  `csgo\bin\x64\server.dll.bak_preV65CoachRestore_20261216`。
- 本地 `de_dust2` 40 秒：
  - 进程存活，模块列表加载 `d:\csgo_x64test_dsh\csgo\bin\x64\server.dll`；
  - `Host_NewGame` 2、`Engine Error` 0、`Unable to localize` 0、`PNG load error` 0；
  - `PrecacheScriptSound` 3、`Failed to load models` 2、`multiply defined` 1。

## 四、边界

- 未实际加载含 coach 的 round backup 验证 `m_iCoachingTeam`/观察者流程；未与 2023 逐指令核对 `HandleCommand_JoinTeam` 的 `bQueue`/`iCoachTeam` 参数取值。
- `SaveRoundDataInformation` 仍为空；本轮仅 Load 侧识别 coach。
- 仅重建/部署 server；资源层未改。目标保持 active。

## 五、产物

- `work\src_backfill\v65_v4_coach_restore.patch`
- `work\src_backfill\cs_gamerules.cpp.origV65`
- `work\x64test\v65_v4_coach_restore\server.dll`、`server_build.log`
- `work\x64test\v65_v4_coach_restore\client_console_v65_local_20261216.log`
- `work\x64test\v65_v4_coach_restore\v65_v4_coach_restore_evidence.txt`
