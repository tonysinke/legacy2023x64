# 99 · 第二批 2019→2023 函数级行为差异核对（V6–V10）

> 更新（报告 100）：V6 的 `inair` 已通过 2023 官方二进制字符串扫描确认不存在；已移除该块并生成 V6/V9 工作区回填补丁。详见 [reports/100_v6_inair_and_v6_v9_backfill.md](100_v6_inair_and_v6_v9_backfill.md)。

> 更新（报告 127）：V7 的 `CItemCash::MyTouch`、`Spawn`、`Precache`、`UTIL_SpawnPhysicalCash` 及 `sv_dz_cash_mega_bundle_size` 已按 2023 行为回填；Mega 分支的 `spawnType==2` 调用方尚未回填。详见 [reports/127_v7_cash_mega_bundle_backfill.md](127_v7_cash_mega_bundle_backfill.md)。

> 更新（报告 129）：V10 底层 NO_STEAM 构建下 `CItem_Healthshot::DropHealthshot` 扣弹不生成拾取物的问题已补直接创建/绑定回退；2023 `CSWeaponDrop` 的 healthshot 分支仍未回填。详见 [reports/129_v10_healthshot_nosteam_fallback.md](129_v10_healthshot_nosteam_fallback.md)。

> 更新（报告 130）：`CSWeaponDrop` 的 Vector 重载已增加 healthshot 堆叠保护，覆盖直接调用/死亡掉落路径；2023 的切换新实体并继续 CSWeaponDrop 的逐行实现仍未完全对齐。详见 [reports/130_v10_csweapondrop_healthshot_guard.md](130_v10_csweapondrop_healthshot_guard.md)。

> 更新（报告 131）：抽出 `CItem_Healthshot::CreateDroppedHealthshot()`，并让 `CSWeaponDrop` 在 Ammo>1 时切换到新 healthshot 后继续常规掉落流程；V10 核心结构已接近 2023，运行时 healthshot drop 与剩余状态细节仍未验证。详见 [reports/131_v10_healthshot_create_continue.md](131_v10_healthshot_create_continue.md)。

> 更新（报告 132）：候选重基线新增 V11 `CPhysPropLootCrate::Precache`，补入 `Survival.BonusAward` 预缓存字符串；V11+ 候选仍有大量剩余。详见 [reports/132_v11_lootcrate_bonusaward_precache.md](132_v11_lootcrate_bonusaward_precache.md)。

> 更新（报告 133）：候选重基线新增 V12 `CChicken::Precache`（`models/chicken/festive_egg.mdl`）与 V13 `CBasePlayer::Precache`（`Survival.VO.Taunt4a`）；后者在本地测试数据的 sound script 中缺少条目，产生一条新的预缓存失败。详见 [reports/133_v12_v13_precache_candidates.md](133_v12_v13_precache_candidates.md)。

> 更新（报告 134）：候选重基线新增 V14–V18 5 个 `Precache` 的 `burning_character` 粒子预缓存调用（`CBaseCombatCharacter`、`CPointCommentaryNode`、`CBaseProp`、`CEnvEffectsScript`、`CPropCounter`）。详见 [reports/134_v14_v18_burning_character_precache.md](134_v14_v18_burning_character_precache.md)。

> 更新（报告 135）：候选重基线新增 V19 `CProPlayerData::BInitFromKeyValues` 的 DOB 校验与日期解析（`m_rtDOB`）；本地数据加载无新增缺失 dob 告警。详见 [reports/135_v19_proplayer_dob_validation.md](135_v19_proplayer_dob_validation.md)。

> 更新（报告 136）：候选重基线新增 V20 `CCSBotManager::OnServerShutdown` 的 `SaveToFile` 返回值检查与失败 `DevMsg`。详见 [reports/136_v20_bot_savetofile_failure.md](136_v20_bot_savetofile_failure.md)。

> 更新（报告 137）：候选重基线新增 V21 `dz_door*` 门/可破坏枚举处理（`CBotDoorEnumerator`、`CBotBreakableEnumerator`）；候选 overlay 名称与函数体不完全一致。详见 [reports/137_v21_dz_door_enumerator.md](137_v21_dz_door_enumerator.md)。

> 更新（报告 138）：候选重基线新增 V22 `CSurvivalGameRules::OnRoundRestart` 的 `SPAWN_STAGE_SELECTION` 调试输出与 V23 `CDedicatedServerWorkshopManager::Shutdown` 的 `SaveToFile` 失败检查。详见 [reports/138_v22_v23_spawnstage_workshop.md](138_v22_v23_spawnstage_workshop.md)。

> 更新（报告 139）：候选重基线新增 V24 `CCSGameRules::CheckRespawnWaves` 的 `guardian_wave_restart` 事件创建与触发。详见 [reports/139_v24_guardian_wave_restart_event.md](139_v24_guardian_wave_restart_event.md)。

> 更新（报告 140）：候选重基线新增 V25 `CCSPlayer::HandleCommand_JoinTeam` 的非热身期退出教练守卫与提示。详见 [reports/140_v25_coach_warmup_guard.md](140_v25_coach_warmup_guard.md)。

> 更新（报告 141）：候选重基线新增 V26 `CMultiplayRules` 的 `bspconvar_whitelist.txt` 缺失 cvar 警告；本地启动暴露 57 个尚未实现的 2023 cvar。详见 [reports/141_v26_whitelist_missing_cvar_warning.md](141_v26_whitelist_missing_cvar_warning.md)。

> 更新（报告 142）：候选重基线新增 V27 `CCSPlayer::BumpWeapon` 的生存模式 `weapon_bumpmine` 拾取分支；当前 2019 源码无 bumpmine 武器类，分支暂为休眠依赖。详见 [reports/142_v27_bumpmine_pickup_branch.md](142_v27_bumpmine_pickup_branch.md)。

> 更新（报告 143）：候选重基线新增 V28 `TeamCashAward::BONUS_SHORTHANDED` 的枚举、`cash_team_bonus_shorthanded` cvar、取值 case 与 token；生产方奖励逻辑仍待实现。详见 [reports/143_v28_shorthanded_cvar_enum_token.md](143_v28_shorthanded_cvar_enum_token.md)。

> 更新（报告 144）：缺失 cvar 清单新增 V29 `mp_suicide_penalty`（默认 1）并接入现有 `UseSuicidePenalty()` 门控，默认保持原行为。详见 [reports/144_v29_suicide_penalty_cvar.md](144_v29_suicide_penalty_cvar.md)。

> 更新（报告 145）：缺失 cvar 清单新增 V30 `sv_guardian_health_refresh_per_wave`（默认 50）并接入 Guardian 生命刷新公式，默认保持原行为。详见 [reports/145_v30_guardian_health_refresh.md](145_v30_guardian_health_refresh.md)。

> 更新（报告 146）：缺失 cvar 清单新增 V31 `sv_guardian_respawn_health`（默认 50），并按 2023 路径区分 respawn 与 wave refresh 的 base。详见 [reports/146_v31_guardian_respawn_health.md](146_v31_guardian_respawn_health.md)。

> 更新（报告 147）：缺失 cvar 清单新增 V32 `sv_guardian_spawn_health_ct/t`（默认 100），并在 `CCSPlayer::Spawn()` 后按 Guardian 队伍设置初始 `m_iHealth`。详见 [reports/147_v32_guardian_spawn_health.md](147_v32_guardian_spawn_health.md)。

> 更新（报告 148）：缺失 cvar 清单新增 V33 `mp_guardian_give_random_grenades_to_bots`（默认 1），并在 `CheckRespawnWaves` 中门控 Guardian bot 随机手雷发放。详见 [reports/148_v33_guardian_bot_grenades.md](148_v33_guardian_bot_grenades.md)。

> 更新（报告 149）：缺失 cvar 清单新增 V34 `bot_max_visible_smoke_length`（默认 200），并将 Bot 烟雾透视阈值从 `0.7f * SmokeGrenadeRadius` 改为该 cvar。详见 [reports/149_v34_bot_smoke_length.md](149_v34_bot_smoke_length.md)。

> 更新（报告 150）：缺失 cvar 清单新增 V35 `mp_guardian_force_collect_hostages_timeout`（默认 50），并在 `CCSBot::CoopUpdateChecks` 中替换硬编码的 50 秒强制收人质超时。详见 [reports/150_v35_guardian_hostage_timeout.md](150_v35_guardian_hostage_timeout.md)。

> 更新（报告 151）：缺失 cvar 清单新增 V36 `sv_warmup_to_freezetime_delay`（默认 4），并在 `CCSGameRules::Think` 的热身结束路径中替换硬编码 4 秒延迟。详见 [reports/151_v36_warmup_delay.md](151_v36_warmup_delay.md)。

> 更新（报告 152）：缺失 cvar 清单新增 V37 `mp_dronegun_stop`（默认 0），并在 `CDronegun::ServerThink` 的目标搜索前加入 AI 停止门控。详见 [reports/152_v37_dronegun_stop.md](152_v37_dronegun_stop.md)。

> 更新（报告 153）：缺失 cvar 清单新增 V38 `sv_guardian_reset_c4_every_wave`（默认 0），并在 `CheckRespawnWaves` 末尾加入移除 weapon_c4 后调用 `GiveC4ToRandomPlayer()` 的重置逻辑。详见 [reports/153_v38_guardian_reset_c4.md](153_v38_guardian_reset_c4.md)。

> 更新（报告 154）：缺失 cvar 清单新增 V39 三个 Guardian cvar 注册（`sv_guardian_extra_equipment_ct/t`、`sv_guardian_refresh_ammo_for_items_on_waves`），暂未接线行为。详见 [reports/154_v39_guardian_extra_equipment_cvars.md](154_v39_guardian_extra_equipment_cvars.md)。

> 更新（报告 155）：缺失 cvar 清单新增 V40 第二批六个 cvar 注册（HUD/声音/人质/Guardian UI），暂未接线行为。详见 [reports/155_v40_second_cvar_batch.md](155_v40_second_cvar_batch.md)。

> 更新（报告 156）：缺失 cvar 清单新增 V41 剩余 23 个 server ConVar 注册（AI BT、Retake、技术暂停、bot AI BT、versus screen），白名单警告降至 13 条；行为暂未接线。详见 [reports/156_v41_remaining_cvars.md](156_v41_remaining_cvars.md)。

> 更新（报告 157）：V42 将 `bot_max_hearing_distance_override` 接入 `CCSBot::OnAudibleEvent` 的听觉距离判定。详见 [reports/157_v42_bot_hearing_override.md](157_v42_bot_hearing_override.md)。

> 更新（报告 158）：V43 将 `sv_guardian_extra_equipment_ct/t` 接入 `CCSPlayer::Spawn()` 的 Guardian 额外初始装备发放。详见 [reports/158_v43_guardian_extra_equipment.md](158_v43_guardian_extra_equipment.md)。

> 更新（报告 159）：V44 将 `sv_guardian_refresh_ammo_for_items_on_waves` 接入 `CCSGameRules::CheckRespawnWaves` 的每波弹药补满逻辑。详见 [reports/159_v44_guardian_refresh_ammo.md](159_v44_guardian_refresh_ammo.md)。

> 更新（报告 160）：V45 将 `mp_hostages_spawn_force_positions_xyz` 接入 `CCSGameRules::RestartRound` 的人质出生坐标覆盖。详见 [reports/160_v45_hostage_xyz.md](160_v45_hostage_xyz.md)。

> 更新（报告 161）：V46 将 `sv_hide_roundtime_until_seconds` 接入客户端 Panorama 的 spectator/teamcounter 回合计时器隐藏逻辑。详见 [reports/161_v46_hide_roundtime.md](161_v46_hide_roundtime.md)。

> 更新（报告 162）：V47 为 `CS_UM_StopSpectatorMode`（usermessage 29）补客户端 handler，调用 `ResetObserverMode()`。详见 [reports/162_v47_stop_spectator_mode.md](162_v47_stop_spectator_mode.md)。

> 更新（报告 163）：V48 过滤材质系统对引擎自动变量 `$flags`/`$flags_defined`/`$flags2`/`$flags_defined2` 的 multiply-defined 警告，运行时重复材质变量警告 65→1。详见 [reports/163_v48_duplicate_flag_warning.md](163_v48_duplicate_flag_warning.md)。

> 更新（报告 164）：V49 在 `econ_item_view.cpp` 为 M4A4 `paint_data` 基名 `rif_m4a1` 增加模型材质 `M4A4` 回退匹配（C11 兼容尝试）。详见 [reports/164_v49_m4a4_material_alias.md](164_v49_m4a4_material_alias.md)。

> 更新（报告 165）：V50 回填 V8 所需的 `sv_dz_squad_wipe_reward` cvar 声明（仅注册，payout/通知仍待实现）。详见 [reports/165_v50_squad_wipe_reward_cvar.md](165_v50_squad_wipe_reward_cvar.md)。

> 更新（报告 166）：V51 回填 V28 的 `mp_shorthanded_cash_bonus_round_delay` 与 `mp_shorthanded_cash_bonus_ignore_kicked` cvar 声明（生产方 payout/通知仍待实现）。详见 [reports/166_v51_shorthanded_cvars.md](166_v51_shorthanded_cvars.md)。

> 更新（报告 167）：V52 在 Panorama 本地化缺失分支为 26 个 UI token 增加内建中文 fallback，本地 `Unable to localize` 36→0；非官方 localization 数据，属于兼容兜底。详见 [reports/167_v52_panorama_localization_fallbacks.md](167_v52_panorama_localization_fallbacks.md)。

> 更新（报告 168）：V53 在 `OnPlayerKilled` 增加 squad wipe 现金发放基础逻辑（`AddAccount(..., "squad_wipe")`），并把 Panorama fallback token 扩展到 28 个；完整 V8 通知/事件仍未实现。详见 [reports/168_v53_squad_wipe_payout.md](168_v53_squad_wipe_payout.md)。

> 更新（报告 169）：V54 在 squad wipe payout 后创建 `show_survival_respawn_status` 事件并加入 3 个 survival fallback token；V8 的 payout 客户端文字与降级通知仍未实现。详见 [reports/169_v54_squad_wipe_event.md](169_v54_squad_wipe_event.md)。

> 更新（报告 170）：V55 在 squad wipe payout 分支加入 `ClientPrint` 文字提示，并在客户端 `ClientModeCSNormal::Init` 注册 3 个 survival HUD token fallback；V8 降级通知仍未实现。详见 [reports/170_v55_squad_wipe_print.md](170_v55_squad_wipe_print.md)。

> 更新（报告 171）：V56 在 `CCSPlayer::UpdateTeamLeaderPlaySound` 的 `UI.ArmsRace.Demoted` 后补发 `show_survival_respawn_status` 降级通知事件；V8 主体通知链已基本接通，但仍未做 ArmsRace 运行时验证。详见 [reports/171_v56_survival_demotion_event.md](171_v56_survival_demotion_event.md)。

- 日期：2026-12-15
- 依据：`work\server_2019_2023_string_delta_candidates_filtered.csv`、`work\server23_name_overlay_v2.csv`、2019 源（当前 `links\2023_port` 工作副本）、2023 `server.dll`、Ghidra 工程 `D:\ghidra_proj\csgo23`
- 证据：`work\diff_round2_decomp.txt`（V6–V8 与质量审计）、`work\diff_round2b_decomp.txt`（V9–V10）；Ghidra 只读脚本 `work\ghidra_decompile_diff_round2*.bat`
- 结论：本批确认 5 个当前快照源仍缺少的 2023 行为差异（V6–V10），并剔除 1 个误匹配、2 个当前源已经回填的候选。**本轮只做差异核对与证据落盘，尚未回填源码或重建 x64 服务器，整体目标仍未完成。**

## 一、结论表

| # | 当前快照函数（2019 源行） | 2019 VA / size | 2023 VA / size | 判定 |
|---|---|---|---:|---|
| V6 | `CCSGameRules::CreateWeaponKillGameEvent`（`cs_gamerules.cpp:6344-6507`） | `0x107797e0` / 560 | `0x10412a90` / 1458 | 部分核验：2023 新增 `stomp_damage` 分支；当前源 `inair` 字段待查 |
| V7 | `CItemCash::MyTouch`（`item_cash.cpp:74-127`） | `0x1070c170` / 496 | `0x10581a20` / 1033 | 已核验新增字符串/事件：Survival 拾取反馈、现金数量与 `item_pickup_slerp` |
| V8 | `CSurvivalGameRules::OnPlayerKilled`（`cs_gamerules_survival.cpp:3710-3850`） | `0x1075de50` / 1952 | `0x10568930` / 2380 | 已核验新增小队全灭奖励/通知与 ArmsRace 升降级通知 |
| V9 | `CServerGameDLL::ApplyGameSettings`（`cs_gameinterface.cpp:494-666`） | `0x1042c4f0` / 1120 | `0x103f65d0` / 1181 | 已核验 `game/gamemodeflags` → `sv_game_mode_flags` 和带字节数的命令日志 |
| V10 | `CCSPlayer::CSWeaponDrop`（`cs_player.cpp:8887-9185`） | `0x103e9820` / 2496 | `0x10474b70` / 3913 | 部分核验：2023 开头新增 healthshot 掉落实路径 |

机器台账：`work\verified_diffs_round2.csv`；质量审计：`work\quality_audit_round2.csv`。

## 二、逐项证据

### V6 `CCSGameRules::CreateWeaponKillGameEvent`

- 2023 反编译 `diff_round2_decomp.txt:380-594`（入口 `0x10412a90`）仍创建 kill 事件并设置 `weapon_itemid`、`weapon_fauxitemid`、`weapon_originalowner_xuid`、`noscope`、`thrusmoke`、`attackerblind` 等字段；这些字段在当前快照源 `cs_gamerules.cpp:6344-6507` 中大多已由 `[CSGO2019] Restored` 代码包含。
- **当前源仍缺少**：2023 在特定模式/击杀者条件和 `CTakeDamageInfo` 的 `0x20` 标志成立时，把武器名设为 `stomp_damage`（`diff_round2_decomp.txt:492`）；当前快照源中 `stomp_damage` 出现次数为 0。
- **待核对项**：当前快照源在 6489-6504 设置 `inair`，而 2023 `server.dll` 与 `client.dll` 的字符串表中都没有 `inair\0`。`inair` 可能是当前移植时从另一个官方版本回填的额外行为，也可能在 2023 中被移除/改名；回填 V6 之前必须先核对这一点。该问题在候选 CSV 中没有出现（2019 参考构建的 19-only 字符串为空），只有将当前快照源与 2023 反编译直接比较才暴露出来。
- 状态：`verified_partial`（`stomp_damage` 已确认，`inair` 开放）。

### V7 `CItemCash::MyTouch`

- 2023 反编译 `diff_round2_decomp.txt:598-725` 显示，除原有的 `item_cash_%s`、`dz_item_interaction`、拾取动画外，新版本还：
  - 播放 `Survival.ItemPickup`、`Survival.GrabMoneyFromBag`、`Survival.DestroyMoneyBag`、`tr.Popup` 等反馈/音效路径（约 624-646 行）；
  - 用物品自身的现金数量字段乘以 `sv_dz_cash_bundle_size` 计算入账（约 648-664 行），而当前 2019 风格实现直接把 `sv_dz_cash_bundle_size.GetInt()` 入账；
  - 在拾取动画路径中发送 `item_pickup_slerp` 事件（`behavior=2`、`index`），并走新的拾取/动画处理（约 697-719 行）。
- 当前快照源 `item_cash.cpp:74-127` 不含 `Survival.GrabMoneyFromBag`、`Survival.DestroyMoneyBag`、`item_pickup_slerp`、`tr.Popup`；字段偏移和具体虚拟方法名还需在回填时逐行还原。
- 状态：`verified_function_strings`。

### V8 `CSurvivalGameRules::OnPlayerKilled`

- 2023 反编译 `diff_round2_decomp.txt:729-1036` 显示小队全灭/Re-deploy 阶段的额外逻辑：
  - 小队全灭时：调用 `UI.ArmsRace.BecomeMatchLeader`、按 `sv_dz_cash_bundle_size` 计算并发放 `squad_wipe` 奖励、使用 `#Survival_SquadWipePayout` 格式化、创建 `show_survival_respawn_status` 事件（`loc_token=#Survival_SquadWipe`、`duration=4`）（约 810-848 行）。
  - 玩家降级时：播放 `UI.ArmsRace.Demoted` 并发送 `show_survival_respawn_status` 事件（`loc_token=#Survival_Respawn_Unavailable`、`duration=3`）（约 889-899 行）。
- 当前快照源 `cs_gamerules_survival.cpp:3710-3850` 只在 `SPAWN_STAGE_NONE` 时设置 `CS_DEATH_SQUAD_WIPE` 标志，不含上述 payout/通知/事件字符串或对应调用。
- 状态：`verified_function_strings`；小队全灭 payout 的精确触发条件、额外 `+5` 数值和完整控制流仍需回填时逐行核对。

### V9 `CServerGameDLL::ApplyGameSettings`

- 2023 反编译 `diff_round2b_decomp.txt:1-155`：
  - 读取 `game/gamemodeflags`（约 135 行），把它作为 `sv_game_mode_flags %d\n` 追加到服务器命令（136 行）。
  - 命令日志改为 `Executing server command (%u bytes):\n%s\n---\n`，带实际命令字节数（148-149 行）。
- 当前快照源 `cs_gameinterface.cpp:494-666` 中没有 `sv_game_mode_flags`、`game/gamemodeflags` 或 `Executing server command (%u bytes):`；仍使用旧的 `Executing server command:\n%s\n---\n`。
- 状态：`verified_new_strings`。

### V10 `CCSPlayer::CSWeaponDrop`

- 2023 反编译 `diff_round2b_decomp.txt:159-632`（候选入口 `0x10474b70`）在函数开头新增 healthshot 处理：
  - 取得 `weapon_healthshot` 物品定义和 `AMMO_TYPE_HEALTHSHOT`（约 226-251 行）；
  - 当玩家持有 healthshot 且计数大于 1 时，消耗一个 healthshot 并生成/更新一个 healthshot pickup，随后走武器槽与拾取处理（约 252-354 行）；
  - 后续还有 healthshot 武器类型/掉落相关分支（约 297-354 行）。
- 当前快照源 `cs_player.cpp:8887-9185` 中不出现 `AMMO_TYPE_HEALTHSHOT` 或 `weapon_healthshot`；开头直接进行 Survival 高亮判断。
- 状态：`verified_partial`；候选入口有多个 `CSWeaponDrop` 重载，反编译签名的具体重载归属与 healthshot 分支的完整源码还原留待回填时确认。

## 三、质量审计：误匹配与已回填候选

本批候选来自 `work\server_2019_2023_string_delta_candidates_filtered.csv`；该表的 2019 侧是较早的 2019 x86 参考构建，而当前 `links\2023_port` 快照源已包含另一作者的若干 `[CSGO2019] Restored` 回填。因此不能只凭 23-only 字符串计数认定存在剩余差异。

- **Q1 `Helper_IsGraphicTool`（2019 `0x106c6cb0`，2023 `0x105d8e30`，`B_multi_anchor`）**：误匹配。`diff_round2_decomp.txt:1-376` 是一个 5 参数对象工厂函数，分配 `0x28`-`0x30` 字节对象并写入多个 vtable，和 2019 源中 4 行的“是否图形工具”判定函数不符。该候选已从本批 V 列表剔除。
- **Q2 `CCSGameRules::DeathNotice`（2019 `0x10779a10`，2023 `0x10413050`）**：当前快照源 `cs_gamerules.cpp:6515-6561` 已经包含 `assistedflash`、`distance`、`wipe` 以及调用 `CreateWeaponKillGameEvent` 的结构，和 `diff_round2_decomp.txt:1040-1159` 一致；不再作为新差异计入。
- **Q3 `CItemSelectionCriteria::BInitFromKV`（2019 `0x1064d440`，2023 `0x105ee9b0`）**：当前快照源 `item_selection_criteria.cpp:152-170` 已有 2023 的 `conditions/field/operator/value/required` 解析和 730 官方函数注释；本轮仅做源码检查、未反编译该 2023 函数，未计入 V 列表。
- 候选过滤流程需要增加两项检查：一是用**当前快照源**而非旧 2019 参考构建计算 23/19 字符串差；二是对接受候选做反编译与函数体结构核对，低锚点（`unique_shared=0` 的 `B_multi_anchor`）默认不进入结论表。

## 四、下一步

1. 先解决 V6 的 `inair` 差异：确认 2023 是否把该事件字段移到别处或删除，再决定是否回填/删除当前源的额外代码。
2. 将 V6（`stomp_damage`）、V7、V8、V9、V10 的 2023 行为回填到源码副本；V7/V8/V10 需要把反编译里的虚拟调用、字段偏移和常量还原为可编译的成员访问。
3. 更新候选过滤流程，使后续轮次以当前快照源为基线；继续寻找 Q1 `Helper_IsGraphicTool` 的真正 2023 函数和剩余 A 级差异。
4. 上述回填必须经过 C1 的源码集成/干净构建后才能在 x64 服务器上验证。

## 五、产物

- `work\diff_round2_decomp.txt`：V6–V8 与 Q1/Q2 反编译
- `work\diff_round2b_decomp.txt`：V9–V10 反编译
- `work\verified_diffs_round2.csv`：V6–V10 台账
- `work\quality_audit_round2.csv`：Q1–Q3 审计
- `work\diff_round2_addrs.txt`、`work\diff_round2b_addrs.txt`、`work\ghidra_decompile_diff_round2*.bat`：反编译输入与复现脚本

目标保持 active；本轮尚未重建 x64 服务器或完成源码回填。
