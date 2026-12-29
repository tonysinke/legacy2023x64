# 153 · V38 候选：`sv_guardian_reset_c4_every_wave` 每波重置 C4

- 日期：2026-12-15
- 关联：报告 141（缺失 cvar 清单）
- 状态：**已添加 `sv_guardian_reset_c4_every_wave`，并在 `CheckRespawnWaves` 末尾加入“已埋包且 cvar 为真时移除所有 weapon_c4 并重新给予随机玩家 C4”的逻辑。**

## 一、候选与证据

- 2023 初始化数据：
  - 默认值 `"0"`；
  - flags `0x80004` = `FCVAR_GAMEDLL | FCVAR_RELEASE`；
  - 该初始化块没有帮助文本指针。
- 2023 `CCSGameRules::CheckRespawnWaves` 末尾逻辑：
  - 若 `m_bBombPlanted` 为真且 `sv_guardian_reset_c4_every_wave` 非零：
    - 遍历 `weapon_c4` 实体并移除；
    - 调用一个无参数 helper（`0x1041f780`）。
- helper 的身份存在 overlay 错位：该地址被标为
  `CCSPlayer::ResetRoundBasedAchievementVariables`，但其反编译与当前该函数不符。
  在 2023 `CCSPlayer::GetIntoGame` 中，相同“无 bomber/无 bomb、非 warmup、
  bomb defuse map”条件位置调用的正是这个 helper，对应当前
  `MPRules->GiveC4ToRandomPlayer()`；因此本轮将 helper 按
  `GiveC4ToRandomPlayer()` 处理。

## 二、改动

修改 `shared\cstrike15\cs_gamerules.cpp`：

```cpp
ConVar sv_guardian_reset_c4_every_wave(
    "sv_guardian_reset_c4_every_wave",
    "0",
    FCVAR_GAMEDLL | FCVAR_RELEASE );

// CCSGameRules::CheckRespawnWaves, at function end:
if ( m_bBombPlanted && sv_guardian_reset_c4_every_wave.GetBool() )
{
    for ( CBaseEntity *pC4 = gEntList.FindEntityByClassname( NULL, WEAPON_C4_CLASSNAME );
          pC4; pC4 = gEntList.FindEntityByClassname( pC4, WEAPON_C4_CLASSNAME ) )
    {
        UTIL_Remove( pC4 );
    }
    GiveC4ToRandomPlayer();
}
```

默认值 0 保持原行为。

补丁：`work\src_backfill\v38_guardian_reset_c4.patch`

## 三、构建与验证

- v143 server 构建成功：`SERVER_EXIT=0`，0 个 error；`cs_gamerules.cpp` 重编。
- 新 `server.dll`：13,134,336 字节，SHA-256
  `43264970ea11c3fa6c8eb3356d70ab7c74ffbff6cf97b0a8eea3da219869da67`。
- 上一版 `server.dll`（`dbe3fd90...`，13,134,336 字节）已备份为
  `csgo\bin\x64\server.dll.bak_preV38GuardianResetC4_20261215`。
- DLL 字符串计数：`sv_guardian_reset_c4_every_wave` 旧=0 → 新=1。
- 白名单缺失 cvar 警告：47 条 / 46 个唯一 → **46 条 / 45 个唯一**。
- 本地 `de_dust2` 40 秒进图存活；`Engine Error`=0、`Late precache`=0；
  `Failed to load models` 保持 2；`PrecacheScriptSound` 保持 3；无 csgo 崩溃事件。

## 四、边界

- helper 映射基于 `GetIntoGame` 调用点条件与 overlay 错位判断，未获得 2023 符号的直接
  确认；该 cvar 逻辑当前只在 `m_bBombPlanted` 为真且 cvar 非零时执行。
- 未在 Guardian 模式实际埋包/波次中验证 C4 重置与重新发放；默认值 0 保持原行为。
- 2023 在 helper 之前可能还有其它状态更新；本轮只回填移除 weapon_c4 与
  `GiveC4ToRandomPlayer()`。
- 官方安装、VPK、`vmtcache.txt` 未改；无残留游戏进程。
- 目标“23版x64源码层补齐”仍未完成，保持 active。

## 五、产物

- `work\src_backfill\v38_guardian_reset_c4.patch`
- `work\src_backfill\cs_gamerules.cpp.origV38`
- `work\x64test\v38_guardian_reset_c4\server.dll`、`server.pdb`、`server_build.log`
- `work\x64test\v38_guardian_reset_c4\client_console_v38_local_20261215.log`
- `work\x64test\v38_guardian_reset_c4\v38_guardian_reset_c4_evidence.txt`
