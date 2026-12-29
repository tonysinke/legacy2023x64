# 138 · V22/V23 候选：`OnRoundRestart` 阶段日志与 Workshop `SaveToFile` 检查

- 日期：2026-12-15
- 关联：报告 99（候选质量审计）、V11+ 候选重基线
- 状态：**已补 `CSurvivalGameRules::OnRoundRestart` 的 `SPAWN_STAGE_SELECTION` 调试输出，以及 `CDedicatedServerWorkshopManager::Shutdown` 的 `SaveToFile` 失败检查。**

## 一、V22 `CSurvivalGameRules::OnRoundRestart`

- 候选：2023 `0x10567d80`（720 字节），2019 `0x1075e5f0`（1312 字节），
  `A_unique_string`；缺失字符串 `SPAWN_STAGE_SELECTION\n`。
- 2023 反编译在设置 `m_spawnStage = SPAWN_STAGE_SELECTION` 后调用
  `DevMsg("SPAWN_STAGE_SELECTION\n")`，随后才设置刷出选择时间并发送
  `#SFUI_SpawnSelectPrepare`/`#SFUI_SpawnSelectBegin`。
- 当前源码已有阶段设置与时间设置，但缺少该调试输出；已在
  `cs_gamerules_survival.cpp` 的 `m_spawnStage = SPAWN_STAGE_SELECTION;` 后补入：

```cpp
DevMsg( "SPAWN_STAGE_SELECTION\n" );
```

## 二、V23 `CDedicatedServerWorkshopManager::Shutdown`

- 候选：2023 `0x104b9360`（422 字节），2019 `0x103abe90`（368 字节），
  `A_unique_string`；缺失字符串：
  `KeyValues::SaveToFile: couldn't open file "%s" in path "%s".` 及 `ugc_collection_cache.txt`。
- 2023 反编译在保存 `ugc_collection_cache.txt` 失败时输出该 `DevMsg`；当前
  `DedicatedServerWorkshopManager::Shutdown` 直接调用 `SaveToFile` 并忽略返回值。
- 当前 `g_szCollectionCacheFileName` 的值已是 `"ugc_collection_cache.txt"`；
  已改为检查返回值：

```cpp
if ( !pOutKV->SaveToFile( g_pFullFileSystem, g_szCollectionCacheFileName, "MOD" ) )
{
    DevMsg( "KeyValues::SaveToFile: couldn't open file \"%s\" in path \"%s\".\n",
            g_szCollectionCacheFileName, "MOD" );
}
```

## 三、构建与验证

- v143 server 构建成功：`SERVER_EXIT=0`，0 个 error；`cs_gamerules_survival.cpp`、
  `dedicated_server_ugc_manager.cpp` 重编。
- 新 `server.dll`：13,131,776 字节，SHA-256
  `2c189e5c72062adebcc82e7c6bba6c186ef755928f698b179e7fb0b1738335a5`。
- 上一版 `server.dll`（`e757146f...`）已备份为
  `csgo\bin\x64\server.dll.bak_preV22V23_20261215`。
- 字符串计数：`SPAWN_STAGE_SELECTION` 旧=0 → 新=1；`KeyValues::SaveToFile...`
  旧=1、新=1（旧 DLL 其他调用点已存在，不能作 0→1 证据）。
- 本地 `de_dust2` 40 秒进图存活；`Engine Error`=0、`Late precache`=0；
  `Failed to load models` 保持 2；`PrecacheScriptSound` 保持 3（报告 133 的
  `Survival.VO.Taunt4a` 数据缺口）；日志未出现 `SPAWN_STAGE_SELECTION` 或
  `KeyValues::SaveToFile`，无 csgo 崩溃事件。

## 四、边界

- `OnRoundRestart` 的调试输出只在 Danger Zone 非热身回合重启时触发；本地
  `de_dust2` 测试没有执行该路径。
- `CDedicatedServerWorkshopManager::Shutdown` 仅 listenserver/工坊缓存关闭时执行，
  失败分支未运行时模拟；2023 的手动保存序列未逐行移植，当前通过返回值检查近似。
- `RewardBombWaveMoney` 的 `bomb_wave_2x`/额外奖励分支依赖 2023 新增玩家标志和
  cvar，本轮未猜测实现。
- 官方安装、VPK、`vmtcache.txt` 未改；无残留游戏进程。
- 目标“23版x64源码层补齐”仍未完成，保持 active。

## 五、产物

- `work\src_backfill\v22_cs_gamerules_survival_onroundrestart_spawnstage.patch`
- `work\src_backfill\v23_dedicated_server_ugc_manager_workshop_savetofile_check.patch`
- `work\x64test\v22_v23_both\server.dll`、`server.pdb`、`server_build.log`
- `work\x64test\v22_v23_both\client_console_v22v23_local_20261215.log`
- `work\x64test\v22_v23_both\v22_v23_both_combined.patch`
- `work\x64test\v22_v23_both\v22_v23_both_evidence.txt`
