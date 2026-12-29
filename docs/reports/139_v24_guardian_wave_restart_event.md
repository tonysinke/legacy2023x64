# 139 · V24 候选：`CheckRespawnWaves` 触发 `guardian_wave_restart` 事件

- 日期：2026-12-15
- 关联：报告 99（候选质量审计）、V11+ 候选重基线
- 状态：**已在 Guardian 模式波次检查块中创建并触发 `guardian_wave_restart` 事件。**

## 一、候选与证据

- 候选：2023 `0x1043eec0`（2024 字节），2019 `0x10775ac0`（1408 字节），
  `A_unique_string`；缺失字符串 `guardian_wave_restart`。
- 候选样本还包含 `CBaseEntity::EmitSound`、`weapon_c4`，这两个字符串已存在于当前源码；
  真正缺失的是事件名 `guardian_wave_restart`。
- 2023 反编译在 `CheckRespawnWaves` 的 `mp_use_respawn_waves == 2` Guardian/Coop
  波次检查块中：
  - 处理 `m_bDontIncrementCoopWave` 与波次编号；
  - 当处于 Guardian 模式时，除了设置波次开始标志，还创建并触发
    `guardian_wave_restart`（`gameeventmanager->CreateEvent`/`FireEvent`，无额外字段）。
- 当前源码在同一块中只设置 `bGuardianWaveStarted = true`，没有该事件。

## 二、改动

修改 `src\game\shared\cstrike15\cs_gamerules.cpp` 的 `CCSGameRules::CheckRespawnWaves`：

```cpp
if ( IsPlayingCoopGuardian() )
{
    bGuardianWaveStarted = true;
    if ( IGameEvent *pGuardianEvent = gameeventmanager->CreateEvent( "guardian_wave_restart" ) )
    {
        gameeventmanager->FireEvent( pGuardianEvent );
    }
}
```

补丁：`work\src_backfill\v24_guardian_wave_restart_event.patch`

## 三、构建与验证

- v143 server 构建成功：`SERVER_EXIT=0`，0 个 error；`cs_gamerules.cpp` 重编。
- 新 `server.dll`：13,131,776 字节，SHA-256
  `5af9691eff097bcb0279e0396989430b7069f518430830f5d30a6c3aa6344ad2`。
- 上一版 `server.dll`（`2c189e5c...`）已备份为
  `csgo\bin\x64\server.dll.bak_preV24GuardianWave_20261215`。
- DLL 字符串计数：`guardian_wave_restart` 旧=0 → 新=1。
- 本地 `de_dust2` 40 秒进图存活；`Engine Error`=0、`Late precache`=0；
  `Failed to load models` 保持 2；`PrecacheScriptSound` 保持 3（报告 133 的
  `Survival.VO.Taunt4a` 数据缺口）；日志未出现 `guardian_wave_restart`，无崩溃事件。

## 四、边界

- 本地 `de_dust2` 不进入 Guardian/Coop 波次逻辑，因此事件的实际触发与客户端消费未验证。
- 事件字段为空；2023 的 `FireEvent`（是否广播）在当前源码中使用默认参数，
  未针对网络接收端做行为测试。
- 官方安装、VPK、`vmtcache.txt` 未改；无残留游戏进程。
- 目标“23版x64源码层补齐”仍未完成，保持 active。

## 五、产物

- `work\src_backfill\v24_guardian_wave_restart_event.patch`
- `work\src_backfill\cs_gamerules.cpp.origV24`
- `work\x64test\v24_guardian_wave\server.dll`、`server.pdb`、`server_build.log`
- `work\x64test\v24_guardian_wave\client_console_v24_local_20261215.log`
- `work\x64test\v24_guardian_wave\v24_guardian_wave_evidence.txt`
