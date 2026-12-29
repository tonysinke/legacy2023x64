# 175 · V60：V8 squad wipe `UI.ArmsRace.BecomeMatchLeader` 音效

- 日期：2026-12-16
- 关联：报告 168–171（V8 squad wipe payout / 通知 / 降级事件）
- 状态：**已在 `CSurvivalGameRules::OnPlayerKilled` 的 squad wipe 分支补发 attacker 侧 `UI.ArmsRace.BecomeMatchLeader` 音效；未做 Danger Zone 运行时验证。**

## 一、2023 证据

- 2023 `CSurvivalGameRules::OnPlayerKilled`（VA `0x10568930`）反编译
  （`diff_round2_decomp.txt:729-1036`）在 squad wipe 判定成立后、payout 之前：
  - 取得 attacker，若 attacker 有效且不是 victim，构造只发给 attacker 的 `CRecipientFilter`；
  - 调用 `EmitSound( filter, attacker->entindex(), "UI.ArmsRace.BecomeMatchLeader" )`；
  - 之后才检查小队人数并发放 `squad_wipe` 奖励/发送 `#Survival_SquadWipe` 事件。
- 旧前实现只在 payout 条件（同时要求 `CountSurvivalSquadMembers( pVictim ) > 1`）内做现金/文字/事件，
  没有先播放 leader 音效。

## 二、改动

修改 `cs_gamerules_survival.cpp` 的 `CSurvivalGameRules::OnPlayerKilled`：

1. 将 `CountSurvivalSquadMembers( pVictim ) > 1` 从外层条件下移到 payout 分支；
2. 外层只保留原有 attacker 有效性判断：
   `pAttacker && pAttacker != pVictim && pAttacker->IsAlive() &&`
   `pAttacker->GetTeamNumber() != pVictim->GetTeamNumber()`；
3. 在该外层分支内先构造 `CRecipientFilter`（只含 attacker，reliable），
   调用 `CBaseEntity::EmitSound( filter, pAttacker->entindex(), "UI.ArmsRace.BecomeMatchLeader" )`；
4. 随后保持原 payout 逻辑：`squad_wipe` 现金、`#Survival_SquadWipePayout` ClientPrint、
   `show_survival_respawn_status`（`#Survival_SquadWipe`、userid、duration 4）。

补丁：`work\src_backfill\v60_squad_wipe_leader_sound.patch`。

## 三、构建与验证

- v143 server 构建：`MSBUILD_EXIT=0`，0 个 error；`cs_gamerules_survival.cpp` 重编，链接仅保留既有
  `LNK4042`/`LNK4098` 警告。
- 新 `server.dll`：13,155,840 字节，SHA-256
  `23bda6b88275c4c916fed5e0d9bff2fa1a146c0d7dc589652dd1ee7d164c3857`。
- 上一版 V59 `server.dll`（同大小 13,155,840 字节，SHA `831c7434...`）已备份为
  `csgo\bin\x64\server.dll.bak_preV60SquadWipeLeaderSound_20261216`。
- 本地 `de_dust2` 40 秒：
  - 进程存活，模块列表加载 `d:\csgo_x64test_dsh\csgo\bin\x64\server.dll`；
  - `Host_NewGame` 2、`Engine Error` 0、`Unable to localize` 0、`PNG load error` 0；
  - `PrecacheScriptSound` 3、`Failed to load models` 2、`multiply defined` 1。
- `UI.ArmsRace.BecomeMatchLeader` 字符串此前已由 `CCSPlayer::Precache` 预缓存，因此不以字符串计数作为本轮新增证据。

## 四、边界

- 2023 反编译中 attacker 侧 leader cue 的条件还有 `!bVar1 && !bVar2` 等额外状态判断，其中 `bVar2`
  来自 `FUN_1049a130( pVictim )`；本轮沿用现有 `pAttacker` 有效性/不同队伍判断，未逐项映射这些隐藏条件。
- 未实现同一函数中 2023 的 Demoted 循环、额外 contract-kill 统计调用和复杂 spawn-stage 状态判断；
  这些仍属于 V8 残留。
- 未实际进入 Danger Zone / 小队全灭场景验证音效、payout 与事件。
- 资源层、官方安装、VPK、`vmtcache.txt` 未改。目标保持 active。

## 五、产物

- `work\src_backfill\v60_squad_wipe_leader_sound.patch`
- `work\src_backfill\cs_gamerules_survival.cpp.origV60`
- `work\x64test\v60_squad_wipe_leader_sound\server.dll`、`server_build.log`
- `work\x64test\v60_squad_wipe_leader_sound\client_console_v60_local_20261216.log`
- `work\x64test\v60_squad_wipe_leader_sound\v60_squad_wipe_leader_sound_evidence.txt`
