# 166 · V51 候选：V28 两个 shorthanded cvar 回填

- 日期：2026-12-15
- 关联：报告 143（V28 `BONUS_SHORTHANDED` 部分回填）
- 状态：**已添加 `mp_shorthanded_cash_bonus_round_delay` 与 `mp_shorthanded_cash_bonus_ignore_kicked`；V28 生产方 payout 仍未实现。**

## 一、候选与证据

- 2023 初始化数据：

| cvar | 默认 | flags | 帮助 |
| --- | --- | --- | --- |
| `mp_shorthanded_cash_bonus_round_delay` | `"2"` | `0x82000` = `FCVAR_REPLICATED \| FCVAR_RELEASE` | `number of previous rounds that a team needs to have been shorthanded before they are eligible for the short-handed bonus` |
| `mp_shorthanded_cash_bonus_ignore_kicked` | `"1"` | `0x82000` = `FCVAR_REPLICATED \| FCVAR_RELEASE` | `Determines whether kicked players are included in the assessment for short-handedness` |

- 二者与已注册的 `cash_team_bonus_shorthanded` 同属 V28 shorthanded bonus 配置；
  2023 生产方 `0x1041ebf0` 尚未实现（需映射多个玩家/队伍字段与通知）。
- 当前源码此前没有这两个 cvar 名称。

## 二、改动

修改 `shared\cstrike15\cs_gamerules.cpp`，在 `cash_team_bonus_shorthanded` 之后添加：

```cpp
ConVar mp_shorthanded_cash_bonus_round_delay(
    "mp_shorthanded_cash_bonus_round_delay", "2",
    FCVAR_REPLICATED | FCVAR_RELEASE,
    "number of previous rounds that a team needs to have been shorthanded before they are eligible for the short-handed bonus" );

ConVar mp_shorthanded_cash_bonus_ignore_kicked(
    "mp_shorthanded_cash_bonus_ignore_kicked", "1",
    FCVAR_REPLICATED | FCVAR_RELEASE,
    "Determines whether kicked players are included in the assessment for short-handedness" );
```

补丁：`work\src_backfill\v51_shorthanded_cvars.patch`

## 三、构建与验证

- v143 server 构建成功：`SERVER_EXIT=0`，0 个 error；`cs_gamerules.cpp` 重编。
- 新 `server.dll`：13,145,600 字节，SHA-256
  `9f5b3ad2d0545c016c6b0d3fb8c53281557798c74240b303ae8b475afd49fa7d`。
- 上一版 `server.dll`（`08e83c4c...`，13,145,088 字节）已备份为
  `csgo\bin\x64\server.dll.bak_preV51ShorthandedCvars_20261215`。
- DLL 字符串计数：两个 cvar 名称及各自帮助文本均旧=0 → 新=1。
- 白名单缺失 cvar 警告保持 13 条 / 13 唯一。
- 本地 `de_dust2` 40 秒进图存活；`Engine Error`=0、`Late precache`=0；
  `Failed to load models` 保持 2、`PrecacheScriptSound` 保持 3；无 csgo 崩溃事件。

## 四、边界

- 仅补齐 shorthanded cvar 声明，**未实现** V28 生产方：
  - `cash_team_bonus_shorthanded` 的奖励资格判断、round delay/ignore kicked 逻辑；
  - `AddTeamAccount(..., BONUS_SHORTHANDED, ...)` 的实际调用；
  - `#Notice_Bonus_Shorthanded_*` 通知/本地化。
- 未做 `mp_shorthanded_cash_bonus_round_delay`/`ignore_kicked` 的运行时行为测试。
- 官方安装、VPK、`vmtcache.txt` 未改；无残留游戏进程。
- 目标“23版x64源码层完全补齐”仍未完成，保持 active。

## 五、产物

- `work\src_backfill\v51_shorthanded_cvars.patch`
- `work\src_backfill\cs_gamerules.cpp.origV51`
- `work\x64test\v51_shorthanded_cvars\server.dll`、`server.pdb`、`server_build.log`
- `work\x64test\v51_shorthanded_cvars\client_console_v51_local_20261215.log`
- `work\x64test\v51_shorthanded_cvars\v51_shorthanded_cvars_evidence.txt`
