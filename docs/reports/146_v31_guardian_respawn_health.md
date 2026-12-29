# 146 · V31 候选：`sv_guardian_respawn_health` 与 Guardian respawn/wave base 区分

- 日期：2026-12-15
- 关联：报告 145（V30 Guardian health_refresh）
- 状态：**已添加 `sv_guardian_respawn_health`，并修正 Guardian 生命 base 的 `bAdditive` 分支：respawn 使用 respawn_health，wave refresh 使用 health_refresh_per_wave；成长项继续使用 health_refresh 的 30%。**

## 一、候选与证据

- 2023 `server.dll` 初始化数据确认 `sv_guardian_respawn_health`：
  - 默认值 `"50"`；
  - flags `0x80000` = `FCVAR_RELEASE`；
  - 帮助文本 `"Starting health of guardian players when respawned."`。
- 2023 函数 `0x10488ec0` 按 `param_2` 区分路径：
  - `param_2=1` 使用 `sv_guardian_respawn_health`；
  - `param_2=2` 使用 `sv_guardian_health_refresh_per_wave`；
  - 之后 `rounds > 3` 的成长块使用 `health_refresh_per_wave * 0.3`。
- 当前调用点验证：
  - `CCSPlayer::TryGungameRespawn` 调用 `GiveHealthAndArmorForGuardianMode(false)`，
    对应 2023 `param_2=1`；
  - `cs_gamerules.cpp` 的 wave 刷新路径调用 `GiveHealthAndArmorForGuardianMode(true)`，
    对应 2023 `param_2=2`。
- V30 曾把两种路径的 base 都设为 `health_refresh_per_wave`；本轮修正为：

```cpp
int nHealthPerWave = sv_guardian_health_refresh_per_wave.GetInt();
int nHealthToGive = bAdditive ? nHealthPerWave : sv_guardian_respawn_health.GetInt();
if ( nRoundsPlayed > 3 )
{
    nHealthToGive = MIN( GetMaxHealth(),
        nHealthToGive + ( ( nRoundsPlayed - 3 ) * ( nHealthPerWave * 3 / 10 ) ) );
}
```

## 二、改动

修改 `server\cstrike15\cs_player.cpp`：

- 新增 `sv_guardian_respawn_health` cvar（默认 50、`FCVAR_RELEASE`、帮助文本）。
- `GiveHealthAndArmorForGuardianMode` 的 base 选择改为按 `bAdditive` 区分；
  成长行使用 `nHealthToGive` 作为起点，避免在 `rounds>3` 时覆盖 respawn 的 base。

补丁：`work\src_backfill\v31_guardian_respawn_health.patch`

## 三、构建与验证

- v143 server 构建成功：`SERVER_EXIT=0`，0 个 error；`cs_player.cpp` 重编。
- 新 `server.dll`：13,132,800 字节，SHA-256
  `da32448c975387a371769005a3f79d569bb600d6138eed7b605832c39f2b2225`。
- 上一版 `server.dll`（`146853c4...`，13,132,800 字节）已备份为
  `csgo\bin\x64\server.dll.bak_preV31GuardianRespawn_20261215`。
- DLL 字符串计数：
  - `sv_guardian_respawn_health` 旧=0 → 新=1；
  - `Starting health of guardian players when respawned.` 旧=0 → 新=1。
- 本地 `de_dust2` 40 秒进图存活；`Engine Error`=0、`Late precache`=0；
  `Failed to load models` 保持 2；`PrecacheScriptSound` 保持 3；无 csgo 崩溃事件。
- 白名单缺失 cvar 警告：56 条 / 54 个唯一 → **55 条 / 53 个唯一**，
  `sv_guardian_respawn_health` 不再缺失。

## 四、边界

- 默认值 50 与 V30 的 `health_refresh_per_wave` 默认 50 相同，因此默认行为保持；
  尚未在 Guardian/Coop 中实际触发 respawn 或 wave refresh 对照自定义 cvar 值。
- `sv_guardian_spawn_health_ct/t`（默认 100、初始 spawn 路径）本轮仍未实现。
- 官方安装、VPK、`vmtcache.txt` 未改；无残留游戏进程。
- 目标“23版x64源码层补齐”仍未完成，保持 active。

## 五、产物

- `work\src_backfill\v31_guardian_respawn_health.patch`
- `work\src_backfill\cs_player.cpp.origV31`
- `work\x64test\v31_guardian_respawn\server.dll`、`server.pdb`、`server_build.log`
- `work\x64test\v31_guardian_respawn\client_console_v31_local_20261215.log`
- `work\x64test\v31_guardian_respawn\v31_guardian_respawn_health_evidence.txt`
