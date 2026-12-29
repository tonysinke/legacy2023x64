# 161 · V46 候选：`sv_hide_roundtime_until_seconds` 隐藏 HUD 回合时间

- 日期：2026-12-15
- 关联：报告 155（V40 注册该 cvar）
- 状态：**已在客户端 Panorama HUD 的 spectator 与 teamcounter 计时器更新中接入该 cvar：剩余时间大于阈值时隐藏计时器。默认 0 保持原行为。**

## 一、候选与证据

- 2023 初始化数据（已由 V40 注册）：
  - 默认值 `"0"`，flags `FCVAR_REPLICATED | FCVAR_RELEASE`，无帮助文本。
- 2023 `client.dll` 中存在该 cvar 字符串（1 次），说明它是客户端 HUD 功能；
  2019 客户端源码没有对应逻辑。
- 2023 server 中该 cvar 仅见初始化/析构引用；客户端二进制中的具体使用位置未反编译。
- 当前 2019 客户端有两处活跃的 Panorama 回合计时器更新：
  - `CCSGO_HudSpectator::UpdateTimer()`（`csgo_hudspectator.cpp`）；
  - `CCSGO_HudTeamCounter::UpdateTimer()`（`csgo_hudteamcounter.cpp`）。
  legacy `hud_roundtimer.cpp` 的 HUD 元素注册已注释，不活跃。

## 二、改动

### 1. Spectator HUD

在 `UpdateTimer()` 计算 `nTimer` 与 freeze 倒计时后：

```cpp
static ConVarRef sv_hide_roundtime_until_seconds( "sv_hide_roundtime_until_seconds" );
int nHideUntil = sv_hide_roundtime_until_seconds.GetInt();
if ( nHideUntil > 0 && nTimer > nHideUntil )
{
    m_pTimer->SetVisible( false );
    return;
}
```

### 2. TeamCounter HUD

在 `UpdateTimer()` 计算 `nTimer` 与 freeze 倒计时后：

```cpp
static ConVarRef sv_hide_roundtime_until_seconds( "sv_hide_roundtime_until_seconds" );
int nHideUntil = sv_hide_roundtime_until_seconds.GetInt();
if ( nHideUntil > 0 && nTimer > nHideUntil )
{
    if ( m_pTime )
        m_pTime->SetText( "" );
    m_nLastTimeSet = TIMER_STATE_UNSET;
    return;
}
```

默认值 0 不隐藏；设为正数时，剩余时间大于阈值期间隐藏，降到阈值以内后恢复显示。

补丁：
- `work\src_backfill\v46_hide_roundtime_spectator.patch`
- `work\src_backfill\v46_hide_roundtime_teamcounter.patch`

## 三、构建与验证

- v143 client_panorama 构建成功：`CLIENT_EXIT=0`，0 个 error；
  `csgo_hudspectator.cpp` 与 `csgo_hudteamcounter.cpp` 重编。
- 新 `client_panorama.dll`：24,842,752 字节，SHA-256
  `80d3a1872b7d88885695d11cfbdde16259aa56375012261577c28d4719250fff`。
- 旧版 `client_panorama.dll`（`affde480...`，24,840,704 字节）已备份为
  `csgo\bin\x64\client_panorama.dll.bak_preV46HideRoundtime_20261215`。
- DLL 字符串计数：`sv_hide_roundtime_until_seconds` 旧=0 → 新=1。
- 服务端 `server.dll` 保持 V45 的 `cb4d7684...`（本轮只改客户端）。
- 本地 `de_dust2` 配合 `+sv_hide_roundtime_until_seconds 10` 运行 40 秒存活；
  `Engine Error`=0、`Late precache`=0；`Failed to load models` 保持 2；
  `PrecacheScriptSound` 保持 3；白名单警告保持 13 条 / 13 唯一。

## 四、边界

- 未通过截图/实际对局视觉确认计时器在剩余时间 >10 时确实隐藏、降到 10 以内恢复；
  当前只验证构建、cvar 加载、代码路径与进图稳定性。
- 隐藏方式为 spectator 隐藏 timer panel、teamcounter 清空时间文本；若 2023 使用不同
  的显示/隐藏方式，后续需按客户端反编译再校准。
- `sv_hide_roundtime_until_seconds` 无帮助文本，语义依据 cvar 名与 2023 client 字符串。
- 官方安装、VPK、`vmtcache.txt` 未改；无残留游戏进程。
- 目标“23版x64源码层补齐”仍未完成，保持 active。

## 五、产物

- `work\src_backfill\v46_hide_roundtime_spectator.patch`
- `work\src_backfill\v46_hide_roundtime_teamcounter.patch`
- `work\src_backfill\csgo_hudspectator.cpp.origV46`
- `work\src_backfill\csgo_hudteamcounter.cpp.origV46`
- `work\x64test\v46_hide_roundtime\client_panorama.dll`、`client_build.log`
- `work\x64test\v46_hide_roundtime\client_console_v46_local_20261215.log`
- `work\x64test\v46_hide_roundtime\v46_hide_roundtime_evidence.txt`
