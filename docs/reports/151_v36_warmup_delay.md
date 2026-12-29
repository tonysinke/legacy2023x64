# 151 · V36 候选：`sv_warmup_to_freezetime_delay` 热身到开局延迟

- 日期：2026-12-15
- 关联：报告 141（缺失 cvar 清单）
- 状态：**已添加 `sv_warmup_to_freezetime_delay`，并替换当前 `m_flRestartRoundTime` 与 Survival 热身过渡中的硬编码 4 秒常量。**

## 一、候选与证据

- 2023 初始化数据：
  - 默认值 `"4"`；
  - flags `0x82000` = `FCVAR_REPLICATED | FCVAR_RELEASE`；
  - 帮助文本 `"Delay between end of warmup and start of match."`。
- 2023 `CCSGameRules::Think` 在热身结束进入 match 时读取该 cvar（`GetInt`），并加到
  `gpGlobals->curtime` 作为重启/开局时间。
- 当前 2019 源码使用常量：
  - `const float g_flWarmupToFreezetimeDelay = 4.0f;`
  - `m_flRestartRoundTime = gpGlobals->curtime + g_flWarmupToFreezetimeDelay;`
  - `m_SurvivalRules.DoPlayerExitWarmupTransition( g_flWarmupToFreezetimeDelay );`
  两处都已替换为 `sv_warmup_to_freezetime_delay.GetInt()`。

## 二、改动

修改 `shared\cstrike15\cs_gamerules.cpp`：

```cpp
ConVar sv_warmup_to_freezetime_delay(
    "sv_warmup_to_freezetime_delay",
    "4",
    FCVAR_REPLICATED | FCVAR_RELEASE,
    "Delay between end of warmup and start of match." );

m_flRestartRoundTime = gpGlobals->curtime + sv_warmup_to_freezetime_delay.GetInt();
...
m_SurvivalRules.DoPlayerExitWarmupTransition( sv_warmup_to_freezetime_delay.GetInt() );
```

原 `g_flWarmupToFreezetimeDelay` 常量及其头文件 extern 保留以兼容旧引用，但两处使用已
改为 cvar。默认值 4 保持原行为。

补丁：`work\src_backfill\v36_warmup_delay.patch`

## 三、构建与验证

- v143 server 构建成功：`SERVER_EXIT=0`，0 个 error；`cs_gamerules.cpp` 重编。
- 新 `server.dll`：13,134,336 字节，SHA-256
  `5be30f05653276fa5ff8cef6b6edddd0f3df024de8acc4eed39fa1c15338c28b`。
- 上一版 `server.dll`（`98e936c8...`，13,134,336 字节）已备份为
  `csgo\bin\x64\server.dll.bak_preV36WarmupDelay_20261215`。
- DLL 字符串计数：
  - `sv_warmup_to_freezetime_delay` 旧=0 → 新=1；
  - 帮助文本旧=0 → 新=1。
- 白名单缺失 cvar 警告：49 条 / 48 个唯一 → **48 条 / 47 个唯一**。
- 本地 `de_dust2` 40 秒进图存活；`Engine Error`=0、`Late precache`=0；
  `Failed to load models` 保持 2；`PrecacheScriptSound` 保持 3；无 csgo 崩溃事件。

## 四、边界

- 未在真实热身结束/开局流程中对照自定义延迟值；默认值 4 保持原行为。
- `g_flWarmupToFreezetimeDelay` 常量仍保留定义但不再用于这两处；如需彻底清理可后续
  删除其头文件 extern 与定义。
- 其它缺失 cvar（`sv_hide_roundtime_until_seconds`、`sv_versus_screen_scene_id` 等）
  未实现。
- 官方安装、VPK、`vmtcache.txt` 未改；无残留游戏进程。
- 目标“23版x64源码层补齐”仍未完成，保持 active。

## 五、产物

- `work\src_backfill\v36_warmup_delay.patch`
- `work\src_backfill\cs_gamerules.cpp.origV36`
- `work\x64test\v36_warmup_delay\server.dll`、`server.pdb`、`server_build.log`
- `work\x64test\v36_warmup_delay\client_console_v36_local_20261215.log`
- `work\x64test\v36_warmup_delay\v36_warmup_delay_evidence.txt`
