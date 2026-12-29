# 165 · V50 候选：V8 `sv_dz_squad_wipe_reward` cvar 回填

- 日期：2026-12-15
- 关联：报告 99/100（V8 `CSurvivalGameRules::OnPlayerKilled` 差异）
- 状态：**已回填 2023 的 `sv_dz_squad_wipe_reward` cvar（仅注册，V8 payout/通知逻辑尚未实现）。**

## 一、候选与证据

- 2023 初始化数据：
  - `sv_dz_squad_wipe_reward`；
  - 默认值 `"2"`；
  - flags `0x82000` = `FCVAR_REPLICATED | FCVAR_RELEASE`；
  - 帮助 `"Number of cash bundles to award for eliminating a squad"`。
- 2023 `CSurvivalGameRules::OnPlayerKilled`（`0x10568930`）的 squad wipe 分支：
  - 奖励按 `sv_dz_cash_bundle_size` × `sv_dz_squad_wipe_reward` 计算；
  - 使用 token `"squad_wipe"` 调用玩家账户奖励；
  - 使用 `#Survival_SquadWipePayout` 和 `UI.ArmsRace.BecomeMatchLeader`；
  - 还包含 `show_survival_respawn_status` 事件与完整小队条件。
- 当前 2019 源码：
  - `sv_dz_cash_bundle_size` 已在 `cs_player.cpp` 定义；
  - 没有 `sv_dz_squad_wipe_reward`；
  - `OnPlayerKilled` 只在 `!bHasLiveTeammate && m_spawnStage == SPAWN_STAGE_NONE` 时设置
    `CS_DEATH_SQUAD_WIPE`，未发奖励/通知。
- 反编译条件依赖 `FUN_10561ca0` 的返回值、`m_spawnStage` 与额外控制流；本轮不猜测 payout
  条件，只补齐 cvar 声明。

## 二、改动

修改 `server\cstrike15\cs_player.cpp`，在 `sv_dz_cash_bundle_size` 旁添加：

```cpp
ConVar sv_dz_squad_wipe_reward( "sv_dz_squad_wipe_reward", "2", FCVAR_REPLICATED | FCVAR_RELEASE, "Number of cash bundles to award for eliminating a squad" );
```

补丁：`work\src_backfill\v50_squad_wipe_reward.patch`

## 三、构建与验证

- v143 server 构建成功：`SERVER_EXIT=0`，0 个 error；`cs_player.cpp` 重编。
- 新 `server.dll`：13,145,088 字节，SHA-256
  `08e83c4c0a95af4723cc029f5f54df883981db2eb5130cc95f4b2d17e9d21721`。
- 上一版 `server.dll`（`cb4d7684...`，13,145,088 字节）已备份为
  `csgo\bin\x64\server.dll.bak_preV50SquadWipeReward_20261215`。
- DLL 字符串计数：`sv_dz_squad_wipe_reward` 与帮助文本均旧=0 → 新=1。
- 白名单缺失 cvar 警告保持 13 条 / 13 唯一。
- 本地 `de_dust2` 40 秒进图存活；`Engine Error`=0、`Late precache`=0；
  `Failed to load models` 保持 2、`PrecacheScriptSound` 保持 3；无 csgo 崩溃事件。

## 四、边界

- 本轮仅注册 cvar，**未实现** `OnPlayerKilled` 的 squad wipe 奖励、`show_survival_respawn_status`
  事件、`#Survival_SquadWipePayout` 提示/本地化与降级通知。
- 2023 奖励条件/`FUN_10561ca0` 语义未完全映射；直接修改 payout 条件有误奖励风险，留待后续。
- 未做 Danger Zone 小队全灭运行时验证。
- 官方安装、VPK、`vmtcache.txt` 未改；无残留游戏进程。
- 目标“23版x64源码层完全补齐”仍未完成，保持 active。

## 五、产物

- `work\src_backfill\v50_squad_wipe_reward.patch`
- `work\src_backfill\cs_player.cpp.origV50`
- `work\x64test\v50_squad_wipe_reward\server.dll`、`server.pdb`、`server_build.log`
- `work\x64test\v50_squad_wipe_reward\client_console_v50_local_20261215.log`
- `work\x64test\v50_squad_wipe_reward\v50_squad_wipe_reward_evidence.txt`
