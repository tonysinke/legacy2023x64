# 147 · V32 候选：`sv_guardian_spawn_health_ct/t` 与 Guardian 初始生命

- 日期：2026-12-15
- 关联：报告 145/146（Guardian health_refresh/respawn）
- 状态：**已添加 `sv_guardian_spawn_health_ct/t`，并在 `CCSPlayer::Spawn()` 的 `BaseClass::Spawn()` 之后按 Guardian 模式与队伍设置初始生命。**

## 一、候选与证据

- 2023 `server.dll` 初始化数据确认：
  - `sv_guardian_spawn_health_ct`：默认 `"100"`、flags `FCVAR_RELEASE`、
    帮助 `"Starting health in guardian modes."`；
  - `sv_guardian_spawn_health_t`：默认 `"100"`、flags `FCVAR_RELEASE`、
    同一帮助文本。
- 2023 虚函数 `0x10489ad0`（出现在 3 个 `CCSPlayer` vtable 的同一槽位，
  位于 `RemoveAllItems` 前）逻辑：
  - 仅 gametype 4 / mode 0（Guardian）；
  - 队伍 3（CT）读取 `sv_guardian_spawn_health_ct`，队伍 2（T）读取
    `sv_guardian_spawn_health_t`；
  - 值 >0 时返回该值，否则返回 100。
- 当前 `CCSPlayer::Spawn()` 在 1862 行调用 `BaseClass::Spawn()`，之后没有其他
  `m_iHealth` 赋值；因此在该点之后按同一队伍/模式规则设置初始生命。

## 二、改动

修改 `server\cstrike15\cs_player.cpp`：

```cpp
ConVar sv_guardian_spawn_health_ct( "sv_guardian_spawn_health_ct", "100",
    FCVAR_RELEASE, "Starting health in guardian modes." );
ConVar sv_guardian_spawn_health_t( "sv_guardian_spawn_health_t", "100",
    FCVAR_RELEASE, "Starting health in guardian modes." );

// CCSPlayer::Spawn(), after BaseClass::Spawn():
if ( CSGameRules() && CSGameRules()->IsPlayingCoopGuardian() )
{
    int nSpawnHealth = 100;
    if ( GetTeamNumber() == TEAM_CT )
        nSpawnHealth = sv_guardian_spawn_health_ct.GetInt();
    else if ( GetTeamNumber() == TEAM_TERRORIST )
        nSpawnHealth = sv_guardian_spawn_health_t.GetInt();

    if ( nSpawnHealth > 0 )
        m_iHealth = nSpawnHealth;
}
```

补丁：`work\src_backfill\v32_guardian_spawn_health.patch`

## 三、构建与验证

- v143 server 构建成功：`SERVER_EXIT=0`，0 个 error；`cs_player.cpp` 重编。
- 新 `server.dll`：13,133,312 字节，SHA-256
  `be75676c46af299f07c185f909e5008636f38c50aa68a631bebb1030e2f52607`。
- 上一版 `server.dll`（`da32448c...`，13,132,800 字节）已备份为
  `csgo\bin\x64\server.dll.bak_preV32GuardianSpawnHealth_20261215`。
- DLL 字符串计数：
  - `sv_guardian_spawn_health_ct` 旧=0 → 新=1；
  - `sv_guardian_spawn_health_t` 旧=0 → 新=1；
  - `Starting health in guardian modes.` 旧=0 → 新=1。
- 本地 `de_dust2` 40 秒进图存活；`Engine Error`=0、`Late precache`=0；
  `Failed to load models` 保持 2；`PrecacheScriptSound` 保持 3；无 csgo 崩溃事件。
- 白名单缺失 cvar 警告：55 条 / 53 个唯一 → **53 条 / 51 个唯一**。

## 四、边界

- 2023 helper 是 `CCSPlayer` 虚函数（vtable 槽位靠近 `RemoveAllItems`），本轮没有
  新增同名虚函数覆盖，而是在 `CCSPlayer::Spawn()` 中按相同规则设置初始生命；
  默认值 100 保持现有行为。
- 当前仅设置 `m_iHealth`，不改变 `GetMaxHealth()`；若把 cvar 设为大于基础最大生命，
  后续伤害/治疗上限行为可能与 2023 不同（未验证）。
- 未在 Guardian/Coop 模式中实际 spawn 对照自定义 cvar 值。
- 官方安装、VPK、`vmtcache.txt` 未改；无残留游戏进程。
- 目标“23版x64源码层补齐”仍未完成，保持 active。

## 五、产物

- `work\src_backfill\v32_guardian_spawn_health.patch`
- `work\src_backfill\cs_player.cpp.origV32`
- `work\x64test\v32_guardian_spawn\server.dll`、`server.pdb`、`server_build.log`
- `work\x64test\v32_guardian_spawn\client_console_v32_local_20261215.log`
- `work\x64test\v32_guardian_spawn\v32_guardian_spawn_health_evidence.txt`
