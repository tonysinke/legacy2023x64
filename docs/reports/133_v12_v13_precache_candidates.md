# 133 · V12/V13 候选：`CChicken::Precache` festive_egg 与 `CBasePlayer::Precache` Taunt4a

- 日期：2026-12-15
- 关联：报告 99/132（候选重基线）、V11+ 候选验证
- 状态：**已确认并回填两个当前源码确实缺失的预缓存字符串。**

## 一、候选与证据

### V12：`CChicken::Precache`

- 候选表：2023 入口 `0x1053fc70`（356 字节），2019 入口 `0x10483d40`（192 字节），`A_unique_string`；
  缺失字符串 `models/chicken/festive_egg.mdl`。
- 2023 反编译中 `CChicken::Precache` 有 5 次 `PrecacheModel`；当前源码只有
  `chicken.mdl`、`chicken_zombie.mdl`、`chicken_gone.mdl`、`antlers.mdl` 4 次。
- 已在 `antlers.mdl` 之后补 `models/chicken/festive_egg.mdl`。

### V13：`CBasePlayer::Precache`

- 候选表：2023 入口 `0x1032dad0`（328 字节），2019 入口 `0x10154680`（240 字节），`A_unique_string`；
  缺失字符串 `Survival.VO.Taunt4a`。
- 2023 反编译在 `Player.AmbientUnderWater` 之后、`PrecacheSentenceGroup` 之前调用
  `PrecacheScriptSound("Survival.VO.Taunt4a")`。
- 当前源码该位置缺少此行，已补。

## 二、改动

- `src\game\server\cstrike15\Effects\chicken.cpp`：
  `PrecacheModel( "models/chicken/festive_egg.mdl" );`
- `src\game\server\player.cpp`：
  `PrecacheScriptSound( "Survival.VO.Taunt4a" );`

补丁/备份：

- `work\src_backfill\v12_chicken_precache.patch`
- `work\src_backfill\v13_player_precache.patch`
- `work\src_backfill\v12_v13_precache_combined.patch`
- `work\src_backfill\chicken.cpp.origV12`、`work\src_backfill\player.cpp.origV13`

## 三、构建与验证

- v143 server 构建成功：`SERVER_EXIT=0`，0 个 error；`chicken.cpp`、`player.cpp` 重编。
- 新 `server.dll`：13,130,240 字节，SHA-256
  `add0e42183b40129c5ae5c50b77006dca1ef3c258f4c217bd0fbfd3412139898`。
- 上一版 `server.dll`（`8aea21c4...`）已备份为
  `csgo\bin\x64\server.dll.bak_preV12Precache_20261215`。
- DLL 字符串计数（旧→新）：
  - `models/chicken/festive_egg.mdl` 0→1；
  - `Survival.VO.Taunt4a` 0→1。
- 本地 `de_dust2` 40 秒进图存活；`Engine Error`=0、`Late precache`=0；`Failed to load models` 保持 2 条不变。

## 四、数据缺口/边界

- 本地回归中 `PrecacheScriptSound` 失败计数从 2 增至 3，新增日志：
  `PrecacheScriptSound 'Survival.VO.Taunt4a' failed, no such sound script entry`。
  官方 2023 源码确实会预缓存该声音，这是当前测试运行的声音脚本数据缺少条目，
  不是编译或源码语法问题；为保持源码层对齐，本轮保留该改动。
- `fold` 及 `Survival.VO.Taunt4a` 的具体游戏内触发（如 taunt/ArmsRace 语音）未做行为测试。
- `festive_egg` 在本地 `de_dust2` 日志中未出现；`CChicken::Precache` 的具体触发场景未单独验证。
- 官方安装、VPK、`vmtcache.txt` 未改；无残留游戏进程。
- 目标“23版x64源码层补齐”仍未完成，保持 active。

## 五、产物

- `work\x64test\v12_v13_precache\server.dll`、`server.pdb`、`server_build.log`
- `work\x64test\v12_v13_precache\client_console_v12v13_local_20261215.log`
- `work\x64test\v12_v13_precache\v12_v13_precache_combined.patch`
- `work\x64test\v12_v13_precache\v12_v13_precache_evidence.txt`
