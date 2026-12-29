# 157 · V42 候选：`bot_max_hearing_distance_override` 听觉距离覆盖

- 日期：2026-12-15
- 关联：报告 155（V40 注册该 cvar）
- 状态：**已在 `CCSBot::OnAudibleEvent` 中接入该 cvar：值 >= 0 时覆盖听觉距离 `range`，默认 -1 保持原行为。**

## 一、候选与证据

- 2023 初始化数据（已由 V40 注册）：
  - 默认值 `"-1"`；
  - flags `0x82000` = `FCVAR_REPLICATED | FCVAR_RELEASE`；
  - 帮助 `"Max distance bots can hear targets."`。
- 当前 `CCSBot::OnAudibleEvent` 在 `newNoiseDist` 判定处直接使用传入的 `range`：
  ```cpp
  if (newNoiseDist < range)
  ```
  这正是 bot 能听到目标声音的最大距离语义。
- 2023 server 中该 cvar 仅见初始化/析构引用；本轮按 cvar 帮助和当前听觉判定逻辑
  接线。

## 二、改动

修改 `server\cstrike15\bot\cs_bot_event.cpp`：

```cpp
extern ConVar bot_max_hearing_distance_override;

void CCSBot::OnAudibleEvent( ... float range, ... )
{
    if ( bot_max_hearing_distance_override.GetFloat() >= 0.0f )
    {
        range = bot_max_hearing_distance_override.GetFloat();
    }
    ...
}
```

默认值 -1 不进入覆盖分支，保持原行为；设为 0 时表示听觉距离 0，设为正数时覆盖。

补丁：`work\src_backfill\v42_bot_hearing_override.patch`

## 三、构建与验证

- v143 server 构建成功：`SERVER_EXIT=0`，0 个 error；`cs_bot_event.cpp` 重编
  （1 个 C4819 文件编码警告）。
- 新 `server.dll`：13,144,064 字节，SHA-256
  `ebcc19a75d007ea31983569a57c5f64b6278b2bc20a9d5c8b61f6877589d4516`。
- 上一版 `server.dll`（`08e34744...`，13,143,552 字节）已备份为
  `csgo\bin\x64\server.dll.bak_preV42BotHearingOverride_20261215`。
- DLL 字符串计数：cvar 名与帮助文本旧/新均为 1（本轮无新增注册字符串）。
- 白名单缺失 cvar 警告保持 13 条 / 13 唯一。
- 本地 `de_dust2` 配合 `+bot_max_hearing_distance_override 1500` 运行 40 秒存活；
  `Engine Error`=0、`Late precache`=0；`Failed to load models` 保持 2；
  `PrecacheScriptSound` 保持 3；无 csgo 崩溃事件。

## 四、边界

- 未在真实 Bot 对局中测量“听觉距离从 2000 改为 1500”后的实际听觉行为差异；
  验证仅覆盖 cvar 加载、非默认分支执行路径与进图稳定性。
- 2023 server 中该 cvar 的直接逻辑使用位置未确认（仅见初始化/析构引用）；
  本轮接线依据为帮助文本与当前 `newNoiseDist < range` 判定。
- 官方安装、VPK、`vmtcache.txt` 未改；无残留游戏进程。
- 目标“23版x64源码层补齐”仍未完成，保持 active。

## 五、产物

- `work\src_backfill\v42_bot_hearing_override.patch`
- `work\src_backfill\cs_bot_event.cpp.origV42`
- `work\x64test\v42_bot_hearing_override\server.dll`、`server.pdb`、`server_build.log`
- `work\x64test\v42_bot_hearing_override\client_console_v42_local_20261215.log`
- `work\x64test\v42_bot_hearing_override\v42_bot_hearing_override_evidence.txt`
