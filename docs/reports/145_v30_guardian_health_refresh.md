# 145 · V30 候选：`sv_guardian_health_refresh_per_wave` 与 Guardian 生命公式

- 日期：2026-12-15
- 关联：报告 99（候选质量审计）、报告 141（缺失 cvar 清单）
- 状态：**已添加 `sv_guardian_health_refresh_per_wave`，并让 `GiveHealthAndArmorForGuardianMode` 使用该 cvar 与 30% 每轮成长。**

## 一、候选与证据

- 缺失 cvar 清单包含 `sv_guardian_health_refresh_per_wave`；从 2023
  `server.dll` 初始化代码提取：
  - 默认值 `"50"`；
  - flags `0x80000` = `FCVAR_RELEASE`；
  - 帮助文本 `"Health given to survivors per wave in guardian mode."`。
- 2023 函数 `0x10488ec0` 的 Guardian 生命刷新路径（对应当前
  `CCSPlayer::GiveHealthAndArmorForGuardianMode`）读取该 cvar，并在
  `rounds > 3` 时按 `rounds - 3` 乘以 `int(cvar * 0.3)` 增加生命；
  常量 `0x10989934` 实测为 `0.3f`。
- 当前 2019 实现硬编码：
  - 基础生命 50；
  - `rounds > 3` 时 `50 + (rounds - 3) * 15`。
  这正好等于 cvar=50 时的 `cvar + (rounds - 3) * int(cvar * 0.3)`。
- 该函数在 `CCSPlayer::TryGungameRespawn` 的 Guardian/Coop 重生路径中被调用。

## 二、改动

修改 `server\cstrike15\cs_player.cpp`：

```cpp
ConVar sv_guardian_health_refresh_per_wave(
    "sv_guardian_health_refresh_per_wave", "50", FCVAR_RELEASE,
    "Health given to survivors per wave in guardian mode." );

// GiveHealthAndArmorForGuardianMode:
int nHealthPerWave = sv_guardian_health_refresh_per_wave.GetInt();
int nHealthToGive = nHealthPerWave;
if ( nRoundsPlayed > 3 )
{
    nHealthToGive = MIN( GetMaxHealth(),
        nHealthPerWave + ( ( nRoundsPlayed - 3 ) * ( nHealthPerWave * 3 / 10 ) ) );
}
```

补丁：`work\src_backfill\v30_guardian_health_refresh.patch`

## 三、构建与验证

- v143 server 构建成功：`SERVER_EXIT=0`，0 个 error；`cs_player.cpp` 重编。
- 新 `server.dll`：13,132,800 字节，SHA-256
  `146853c40e82a38c41a3a65e370ce2b853d66c6eb00bc380ab26c066ae2677d4`。
- 上一版 `server.dll`（`1d92f2e0...`，13,132,800 字节）已备份为
  `csgo\bin\x64\server.dll.bak_preV30GuardianHealth_20261215`。
- DLL 字符串计数：
  - `sv_guardian_health_refresh_per_wave` 旧=0 → 新=1；
  - `Health given to survivors per wave in guardian mode.` 旧=0 → 新=1。
- 本地 `de_dust2` 40 秒进图存活；`Engine Error`=0、`Late precache`=0；
  `Failed to load models` 保持 2；`PrecacheScriptSound` 保持 3；无崩溃事件。
- 白名单缺失 cvar 警告：57 条 / 55 个唯一 → **56 条 / 54 个唯一**，
  `sv_guardian_health_refresh_per_wave` 不再缺失。

## 四、边界

- 默认值 50 保持原有 Guardian 生命行为；未在 Guardian/Coop 模式中实际触发
  重生刷新来对照自定义数值，验证为源码公式对比、构建、字符串与白名单。
- 其余已提取的 Guardian health cvar（`sv_guardian_spawn_health_ct/t` 默认 100、
  `sv_guardian_respawn_health` 默认 50）本轮未接入，行为仍待实现。
- 官方安装、VPK、`vmtcache.txt` 未改；无残留游戏进程。
- 目标“23版x64源码层补齐”仍未完成，保持 active。

## 五、产物

- `work\src_backfill\v30_guardian_health_refresh.patch`
- `work\src_backfill\cs_player.cpp.origV30`
- `work\x64test\v30_guardian_health\server.dll`、`server.pdb`、`server_build.log`
- `work\x64test\v30_guardian_health\client_console_v30_local_20261215.log`
- `work\x64test\v30_guardian_health\v30_guardian_health_evidence.txt`
