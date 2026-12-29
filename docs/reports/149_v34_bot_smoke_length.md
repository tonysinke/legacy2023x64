# 149 · V34 候选：`bot_max_visible_smoke_length` 烟雾透视线阈值

- 日期：2026-12-15
- 关联：报告 141（缺失 cvar 清单）
- 状态：**已添加 `bot_max_visible_smoke_length`，并在 `CBotManager::IsLineBlockedBySmoke` 中用该 cvar 替换旧的 `0.7f * SmokeGrenadeRadius` 阈值。**

## 一、候选与证据

- 2023 初始化数据：
  - 默认值 `"200"`；
  - flags `0x82000` = `FCVAR_REPLICATED | FCVAR_RELEASE`；
  - 帮助文本 `"Bots will see players through smoke clouds up to this length."`。
- 2023 函数 `CBotManager::IsVisibleThroughSmoke` 直接以该 cvar 为阈值：
  `local_8 <= (float)cvar` 时可见；对应地，当前
  `CBotManager::IsLineBlockedBySmoke` 返回 `totalSmokedLength > maxSmokedLength`。
- 当前 2019 硬编码为 `0.7f * SmokeGrenadeRadius`；`SmokeGrenadeRadius` 为 166，
  即阈值 116.2。2023 默认阈值是 200，因此默认行为会比旧版更宽松（Bot 能透过更长
  的烟雾看到玩家），这是 2023 值带来的行为变化。

## 二、改动

修改 `shared\cstrike15\bot\bot_manager.cpp`：

```cpp
ConVar bot_max_visible_smoke_length(
    "bot_max_visible_smoke_length",
    "200",
    FCVAR_REPLICATED | FCVAR_RELEASE,
    "Bots will see players through smoke clouds up to this length." );

// CBotManager::IsLineBlockedBySmoke:
const float maxSmokedLength = bot_max_visible_smoke_length.GetFloat();
```

补丁：`work\src_backfill\v34_bot_smoke_length.patch`

## 三、构建与验证

- v143 server 构建成功：`SERVER_EXIT=0`，0 个 error；`bot_manager.cpp` 重编
  （仅有 C4819 文件编码警告，无编译/链接错误）。
- 新 `server.dll`：13,133,824 字节，SHA-256
  `62db43cde1a707e5807534d93a22ecf8336443802cdf933daca67d50e067ddde`。
- 上一版 `server.dll`（`d96c4dd9...`，13,133,824 字节）已备份为
  `csgo\bin\x64\server.dll.bak_preV34BotSmoke_20261215`。
- DLL 字符串计数：
  - `bot_max_visible_smoke_length` 旧=0 → 新=1；
  - 帮助文本旧=0 → 新=1。
- 本地 `de_dust2` 40 秒进图存活；`Engine Error`=0、`Late precache`=0；
  `Failed to load models` 保持 2；`PrecacheScriptSound` 保持 3；无 csgo 崩溃事件。
- 白名单缺失 cvar 警告：52 条 / 50 个唯一 → **51 条 / 49 个唯一**。

## 四、边界

- 默认阈值从 116.2 变为 200，是 2023 默认值导致的行为变化；未在实际对局中构造
  烟雾遮挡并验证 Bot 视线距离。
- 2023 函数名 `IsVisibleThroughSmoke` 与当前 `IsLineBlockedBySmoke` 不同，本轮只
  回填了相同的阈值逻辑；函数名/返回语义保持当前源码。
- 其它 bot 调参 cvar（`bot_max_hearing_distance_override` 等）未实现。
- 官方安装、VPK、`vmtcache.txt` 未改；无残留游戏进程。
- 目标“23版x64源码层补齐”仍未完成，保持 active。

## 五、产物

- `work\src_backfill\v34_bot_smoke_length.patch`
- `work\src_backfill\bot_manager.cpp.origV34`
- `work\x64test\v34_bot_smoke\server.dll`、`server.pdb`、`server_build.log`
- `work\x64test\v34_bot_smoke\client_console_v34_local_20261215.log`
- `work\x64test\v34_bot_smoke\v34_bot_smoke_evidence.txt`
