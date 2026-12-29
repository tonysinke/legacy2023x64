# 148 · V33 候选：`mp_guardian_give_random_grenades_to_bots` 门控

- 日期：2026-12-15
- 关联：报告 145–147（Guardian 生命 cvar）
- 状态：**已添加 `mp_guardian_give_random_grenades_to_bots`，并在 `CheckRespawnWaves` 中按该 cvar 决定是否给 Guardian 机器人随机手雷。**

## 一、候选与证据

- 2023 `server.dll` 初始化数据：
  - 默认值 `"1"`；
  - flags `0x80004` = `FCVAR_GAMEDLL | FCVAR_RELEASE`；
  - 帮助文本 `"If set guardian bots will be given grenades at the beginning of the wave."`。
- 2023 `CCSGameRules::CheckRespawnWaves` 逻辑（`0x1043f31b/320` 引用该 cvar）：
  - cvar == 0 → `m_nGuardianGrenadesToGiveBots = 0`；
  - cvar != 0 → `m_nGuardianGrenadesToGiveBots = RandomInt(2, min(5, m_nGuardianModeWaveNumber))`。
- 当前 2019 代码无条件执行随机赋值：
  `m_nGuardianGrenadesToGiveBots = RandomInt( 2, MIN( 5, m_nGuardianModeWaveNumber ) );`。

## 二、改动

修改 `shared\cstrike15\cs_gamerules.cpp`：

- 在 `mp_guardian_bot_money_per_wave` 后新增：

```cpp
ConVar mp_guardian_give_random_grenades_to_bots(
    "mp_guardian_give_random_grenades_to_bots",
    "1",
    FCVAR_GAMEDLL | FCVAR_RELEASE,
    "If set guardian bots will be given grenades at the beginning of the wave." );
```

- `CheckRespawnWaves` 中改为：

```cpp
if ( mp_guardian_give_random_grenades_to_bots.GetBool() )
    m_nGuardianGrenadesToGiveBots = RandomInt( 2, MIN( 5, m_nGuardianModeWaveNumber ) );
else
    m_nGuardianGrenadesToGiveBots = 0;
```

默认值 1 保持原有随机手雷行为。

补丁：`work\src_backfill\v33_guardian_bot_grenades.patch`

## 三、构建与验证

- v143 server 构建成功：`SERVER_EXIT=0`，0 个 error；`cs_gamerules.cpp` 重编。
- 新 `server.dll`：13,133,824 字节，SHA-256
  `d96c4dd95a91aff6aaf7fbcb8081a351722a93d1109a8add0c4a7dd9b1afaa4c`。
- 上一版 `server.dll`（`be75676c...`，13,133,312 字节）已备份为
  `csgo\bin\x64\server.dll.bak_preV33GuardianGrenades_20261215`。
- DLL 字符串计数：
  - `mp_guardian_give_random_grenades_to_bots` 旧=0 → 新=1；
  - 帮助文本旧=0 → 新=1。
- 本地 `de_dust2` 40 秒进图存活；`Engine Error`=0、`Late precache`=0；
  `Failed to load models` 保持 2；`PrecacheScriptSound` 保持 3；无 csgo 崩溃事件。
- 白名单缺失 cvar 警告：53 条 / 51 个唯一 → **52 条 / 50 个唯一**。

## 四、边界

- 未在 Guardian/Coop 波次中实际触发 bot 手雷发放并对照 cvar 0/1；默认值 1 保持原行为。
- 其它 Guardian cvar（`sv_guardian_extra_equipment_ct/t`、
  `sv_guardian_refresh_ammo_for_items_on_waves`、`sv_guardian_reset_c4_every_wave`）
  未在本轮实现。
- 官方安装、VPK、`vmtcache.txt` 未改；无残留游戏进程。
- 目标“23版x64源码层补齐”仍未完成，保持 active。

## 五、产物

- `work\src_backfill\v33_guardian_bot_grenades.patch`
- `work\src_backfill\cs_gamerules.cpp.origV33`
- `work\x64test\v33_guardian_grenades\server.dll`、`server.pdb`、`server_build.log`
- `work\x64test\v33_guardian_grenades\client_console_v33_local_20261215.log`
- `work\x64test\v33_guardian_grenades\v33_guardian_bot_grenades_evidence.txt`
