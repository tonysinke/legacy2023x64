# 140 · V25 候选：`HandleCommand_JoinTeam` 非热身期禁止退出教练

- 日期：2026-12-15
- 关联：报告 99（候选质量审计）、V11+ 候选重基线
- 状态：**已补非热身期退出教练位置的守卫与提示。**

## 一、候选与证据

- 候选：2023 `0x1047b060`（2999 字节），2019 同函数 2624 字节，`A_unique_string`；
  缺失字符串 `You can only change coaching position during warmup.\n`。
- 2023 反编译在 `CCSPlayer::HandleCommand_JoinTeam` 开头：
  - 当 `m_iCoachingTeam != 0` 且 `iCoachTeam == 0`（正在教练、请求退出教练位置）时；
  - 若 `!IsWarmupPeriod()`，输出 `Msg("You can only change coaching position during warmup.\n")`
    并返回 0；
  - 否则继续执行原有的 `#CSGO_No_Longer_Coach` 通知路径。
- 当前源码在相同条件分支中直接发送 `#CSGO_No_Longer_Coach` 通知，没有热身期限制，
  非热身期也会更新 `m_iCoachingTeam`。

## 二、改动

修改 `src\game\server\cstrike15\cs_player.cpp`：

```cpp
if ( ( m_iCoachingTeam != 0 ) && ( iCoachTeam == 0 ) )
{
    if ( !CSGameRules()->IsWarmupPeriod() )
    {
        Msg( "You can only change coaching position during warmup.\n" );
        return false;
    }
    CReliableBroadcastRecipientFilter filter;
    UTIL_SayText2Filter( ... "#CSGO_No_Longer_Coach", ... );
}
```

补丁：`work\src_backfill\v25_coaching_warmup_guard.patch`

## 三、构建与验证

- v143 server 构建成功：`SERVER_EXIT=0`，0 个 error；`cs_player.cpp` 重编。
- 新 `server.dll`：13,131,776 字节，SHA-256
  `60d12e576464a25c749fc1faee650a5fe5d88edcb416d0ca5f8012eb6b24b51e`。
- 上一版 `server.dll`（`5af9691e...`）已备份为
  `csgo\bin\x64\server.dll.bak_preV25CoachGuard_20261215`。
- DLL 字符串计数：`You can only change coaching position during warmup` 旧=0 → 新=1。
- 本地 `de_dust2` 40 秒进图存活；`Engine Error`=0、`Late precache`=0；
  `Failed to load models` 保持 2；`PrecacheScriptSound` 保持 3（报告 133 的
  `Survival.VO.Taunt4a` 数据缺口）；日志未出现该提示，无 csgo 崩溃事件。

## 四、边界

- 未实际执行教练加入/退出流程，非热身期拒绝分支未运行时验证。
- 2023 的教练处理整体控制流可能还有其他差异；本轮只回填已确认的守卫与提示。
- `BumpWeapon` 的 `weapon_bumpmine` 依赖当前源码不存在的 bumpmine 武器类；
  `UpdateAddonBits` 的 `weapon_shield` 需要新增 addon bit/客户端表，均未猜测实现。
- 官方安装、VPK、`vmtcache.txt` 未改；无残留游戏进程。
- 目标“23版x64源码层补齐”仍未完成，保持 active。

## 五、产物

- `work\src_backfill\v25_coaching_warmup_guard.patch`
- `work\src_backfill\cs_player.cpp.origV25`
- `work\x64test\v25_coach_guard\server.dll`、`server.pdb`、`server_build.log`
- `work\x64test\v25_coach_guard\client_console_v25_local_20261215.log`
- `work\x64test\v25_coach_guard\v25_coach_guard_evidence.txt`
