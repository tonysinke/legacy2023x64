# 172 · V57 候选：V5 `ScorePlayerKill` TeamDM 分数上限与里程碑通知

- 日期：2026-12-16
- 关联：报告 95（V5 差异证据）、报告 171（上一轮 V56）
- 状态：**已按 2023 `server.dll` `0x10428a20` 的反编译回填 `CCSGameRules::ScorePlayerKill` 的 TeamDM 分支，包括 `mp_fraglimit` 结束条件、`firstkill`/`halfway`/`lead`/`onefragleft`/`threefragsleft`/`tenfragsleft` 里程碑音效、`OnARollBrag`/`WonRound` 无线电与 `Intermission_TeamScore_Limit` 日志；未做 TeamDM 运行时验证。**

## 一、改动

修改 `src\game\shared\cstrike15\cs_gamerules.cpp`：

1. 新增 `extern ConVar fraglimit;`（`mp_fraglimit`，由 `multiplay_gamerules.cpp` 定义）。
2. GunGame 入口处，个人 `AddDeathmatchKillScore` 仅在 `mp_dm_teammode.GetInt() < 2` 时调用；`mp_dm_teammode > 1` 时改在 TeamDM 记分块内调用 `AddDeathmatchKillScore( nScore, nBonus, iWepSlot )`。
3. TeamDM 记分前保存击杀前的双方分数；`AddTerroristBonusPoints` / `AddCTBonusPoints` 改为仅在 `!IsWarmupPeriod()` 时调用。
4. 在 TeamDM 的 `ClientPrint` 之后回填 2023 的新逻辑：
   - `m_iRoundWinStatus != WINNER_NONE` 时直接返回；
   - `mp_fraglimit >= 1` 时，先判断 T/CT 是否达到上限；达到则调用
     `TerminateRound( mp_round_restart_delay.GetFloat(), Terrorists_Win / CTs_Win )`；
   - 未达到上限且非热身时，按击杀前/后分数产生里程碑 token：
     `onefragleft`、`threefragsleft`、`tenfragsleft`（剩余 1/3/10）、
     `firstkill`（击杀前双方均为 0）、`halfway`（跨过半场分数且对手未跨过）、
     `lead`（击杀后反超且队长队号变化）；满足剩余分数与 `nBonus` 条件时触发 `OnARollBrag`；
   - 达到上限时：`WonRound` 无线电、`UTIL_LogPrintf` 输出
     `Intermission_TeamScore_Limit`、置 `m_bVoiceWonMatchBragFired`、
     `m_match.SetPhase( GAMEPHASE_MATCH_ENDED )`、
     `m_flRestartRoundTime = gpGlobals->curtime + mp_round_restart_delay.GetInt()`，
     最后 `GoToIntermission( false )`；
   - 里程碑音效通过 5 秒冷却（`mTeamDMLastThinkTime + 5.0f`）限制，向双方队伍玩家发送
     `Felix.TDM_pt_*` / `Felix.TDM_et_*` 音效。
5. 补丁：`work\src_backfill\v57_scoreplayerkill_tdm_fraglimit.patch`；
   改动前副本：`work\src_backfill\cs_gamerules.cpp.origV57`（与 `origV51` 相同，V52–V56 未改该文件）。

### 与 2023 反编译的对应证据

- `mp_fraglimit` 的 ConVar 对象经二进制 xref 确认：`0x10a4bbc0`，名/默认值/帮助分别为
  `mp_fraglimit`、`0`、`The number of kills at which the map ends`。
- `mp_dm_teammode_kill_score`、`mp_dm_teammode_bonus_score`、`mp_round_restart_delay`、
  `mp_dm_teammode` 均通过各自的 ConVar 构造点确认。
- `0x10436790` 反编译首参为 `m_iRoundWinStatus` 守卫，后续按 `param_2` 区分
  `CTs_Win (8)` / `Terrorists_Win (9)`，确认是 `TerminateRound`。
- 队伍分数偏移 `m_match + 0x104e` / `+0x1056` 与 `CCSMatch` 的
  `m_ctScoreTotal` / `m_terroristScoreTotal` 对应。
- `mTeamDMLastWinningTeamNumber`、`mTeamDMLastThinkTime` 已存在于 2019 `cs_gamerules.h`
  （按旧线索 `mTeamDMLastThinkTime` 也用于 TDM 队长判定 Think），本轮复用同一状态字段。
- `0x10407180` 在 `this + 0x1044` 上写入 `5`，确认是 `CCSMatch::SetPhase( GAMEPHASE_MATCH_ENDED )`。
- `0x2cc` 虚调用指向 `CCSGameRules::GoToIntermission`（含 `cs_win_panel_match` / `cs_intermission`）。
- 5 秒冷却常量位于 `0x1098a040`，值为 `5.0f`。

## 二、构建与验证

- v143 server 构建：`MSBUILD_EXIT=0`，0 个 error；`cs_gamerules.cpp` 重编，链接仅保留既有
  `LNK4042` / `LNK4098` 警告。
- 新 `server.dll`：13,148,672 字节，SHA-256
  `d76bde4bb11f32dc58eb949a244ed078362631f228c9a24a9a6a0471f1bbd3b8`。
- 上一版 V56 `server.dll`（13,146,624 字节，SHA `57ac0fc5...`）已备份为
  `csgo\bin\x64\server.dll.bak_preV57TdmFraglimit_20261216`。
- 字符串计数 V56 → V57：
  `Intermission_TeamScore_Limit` 0→1、`Felix.TDM_pt_%s` 0→1、
  `Felix.TDM_et_%s` 0→1、`onefragleft` 2→3、`threefragsleft` 2→3、`tenfragsleft` 2→3；
  `OnARollBrag` 1→1、`WonRound` 2→2、`mp_fraglimit` 1→1。
- 本地 `de_dust2` 40 秒：
  - 进程存活，模块列表中加载 `d:\csgo_x64test_dsh\csgo\bin\x64\server.dll`；
  - `Host_NewGame` 2、`Engine Error` 0、`Unable to localize` 0、`PNG load error` 0；
  - `PrecacheScriptSound` 保持 3、`Failed to load models` 保持 2、`multiply defined` 保持 1。

## 三、边界

- 未实际启动 TeamDM / GunGame 模式验证 fraglimit 结束、里程碑音效、无线电或日志路径；
  本轮仅完成源码回填、构建和普通 `de_dust2` 启动冒烟。
- 2023 反编译中 `CCSPlayer::Radio` 调用点出现 4 个栈参数；当前源码 `CCSPlayer::Radio`
  仍是 3 参数签名。本轮按当前签名调用 `Radio( sound, NULL, true )`，未扩展 `Radio` 本身。
- 2023 `ScorePlayerKill` 中 `mp_dm_teammode > 1` 时个人分的二次 `AddDeathmatchKillScore`
  已按反编译补齐，但其效果与实际模式 2 行为未运行时验证。
- 未改资源层，未改只读官方安装/快照源树；目标仍未完成，保持 active。

## 四、产物

- `work\src_backfill\v57_scoreplayerkill_tdm_fraglimit.patch`
- `work\src_backfill\cs_gamerules.cpp.origV57`
- `work\x64test\v57_tdm_fraglimit\server_build.log`
- `work\x64test\v57_tdm_fraglimit\client_console_v57_local_20261216.log`
- `work\x64test\v57_tdm_fraglimit\v57_tdm_fraglimit_evidence.txt`
- `scripts\make_v57_patch.py`、`scripts\disasm_score_kill.py`、`scripts\find_string_xrefs.py`、
  `scripts\identify_cvars.py`（本轮取证脚本）
