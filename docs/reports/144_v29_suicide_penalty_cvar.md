# 144 · V29 候选：`mp_suicide_penalty` cvar 与 `UseSuicidePenalty()` 门控

- 日期：2026-12-15
- 关联：报告 99（候选质量审计）、报告 141（缺失 cvar 清单）
- 状态：**已添加 `mp_suicide_penalty` cvar，并让现有 `UseSuicidePenalty()` 从硬编码 `true` 改为读取该 cvar。**

## 一、候选与证据

- `mp_suicide_penalty` 在 2023 `server.dll` 的初始化代码中存在：
  - 默认值 `"1"`；
  - flags `0x80000` = `FCVAR_RELEASE`；
  - 帮助文本 `"Punish players for suicides"`。
- 当前 2019 源码没有该 cvar，但已有 `CMultiplayRules::UseSuicidePenalty()` 门控：
  - 定义：`multiplay_gamerules.h`，当前为 `virtual bool UseSuicidePenalty() { return true; }`；
  - 调用：`multiplay_gamerules.cpp` 的 `DeathNotice`（自杀死亡通知）与
    `cs_gamerules.cpp` 的 `PlayerKilled`（`m_nSuicides`/`ScorePlayerSuicide` 惩罚路径）。
- 因此把该 cvar 定义为默认 `"1"`，并让 `UseSuicidePenalty()` 返回
  `mp_suicide_penalty.GetBool()`：默认行为与原先硬编码 `true` 一致；设为 0 可关闭自杀惩罚。

## 二、改动

1. `shared\multiplay_gamerules.h`：
   - 添加 `extern ConVar mp_suicide_penalty;`；
   - `UseSuicidePenalty()` 改为 `return mp_suicide_penalty.GetBool();`。
2. `shared\multiplay_gamerules.cpp`：
   - 在 `REGISTER_GAMERULES_CLASS( CMultiplayRules )` 后新增：

```cpp
ConVar mp_suicide_penalty(
        "mp_suicide_penalty",
        "1",
        FCVAR_RELEASE,
        "Punish players for suicides" );
```

补丁：`work\src_backfill\v29_suicide_penalty_cvar.patch`

## 三、构建与验证

- v143 server 构建成功：`SERVER_EXIT=0`，0 个 error；`multiplay_gamerules.cpp` 重编。
- 新 `server.dll`：13,132,800 字节，SHA-256
  `1d92f2e064a0e36da184b2b4db5ae0ea9e342fca915bf66449c1f84d1ab98d4f`。
- 上一版 `server.dll`（`385bd3ba...`，13,132,288 字节）已备份为
  `csgo\bin\x64\server.dll.bak_preV29SuicidePenalty_20261215`。
- DLL 字符串计数：
  - `mp_suicide_penalty` 旧=0 → 新=1；
  - `Punish players for suicides` 旧=0 → 新=1。
- 本地 `de_dust2` 40 秒进图存活；`Engine Error`=0、`Late precache`=0；
  `Failed to load models` 保持 2；`PrecacheScriptSound` 保持 3；无崩溃事件。
- 白名单缺失 cvar 警告：58 条 / 56 个唯一 → **57 条 / 55 个唯一**，
  `mp_suicide_penalty` 不再缺失。

## 四、边界

- 默认值 `"1"` 保持原有行为；未在运行时执行“设 0 后自杀”的行为对照测试，
  仅通过源码路径（`UseSuicidePenalty()` 调用点）和构建/字符串/白名单验证。
- 本轮只重建 server；共享头/cvar 变更在后续客户端构建时也会编入。
- 其余简单缺失 cvar（如 `sv_hide_roundtime_until_seconds`、
  `sv_warmup_to_freezetime_delay`、`sv_versus_screen_scene_id`）的默认/flags/帮助已提取，
  其行为逻辑仍待后续实现，本轮未一并加入。
- 官方安装、VPK、`vmtcache.txt` 未改；无残留游戏进程。
- 目标“23版x64源码层补齐”仍未完成，保持 active。

## 五、产物

- `work\src_backfill\v29_suicide_penalty_cvar.patch`
- `work\src_backfill\multiplay_gamerules.h.origV29`
- `work\src_backfill\multiplay_gamerules.cpp.origV29`
- `work\x64test\v29_suicide_penalty\server.dll`、`server.pdb`、`server_build.log`
- `work\x64test\v29_suicide_penalty\client_console_v29_local_20261215.log`
- `work\x64test\v29_suicide_penalty\v29_suicide_penalty_evidence.txt`
