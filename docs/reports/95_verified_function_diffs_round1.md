# 95 · 首批 2019→2023 函数级行为差异核对（第一轮）

> 更新（报告 105）：V3 `HandleRadioAliasCommands` 的 4 个 2023 别名已回填到工作副本并通过 v143 server 编译与 srcds 启动冒烟。详见 [reports/105_v3_radio_aliases_backfill.md](105_v3_radio_aliases_backfill.md)。

- 日期：2026-12-15
- 依据：`93` 的字符串差异候选、`94` 的 overlay v2、2019 源码树、2023 `server.dll` 的 Ghidra 工程 `csgo23`
- 证据：`work\decomp_candidates.txt`（6 个 2023 函数的 Ghidra 反编译，共 5,342 行）

## 一、结论表

| # | 2019 函数 | 2019 VA / 源码 | 2023 VA / size | 判定 |
|---|---|---|---:|---|
| V1 | `CInventoryManager::Init` | `0x106bbce0` / `econ_item_inventory.cpp:303-323` | `0x105ca0d0` / 372 | 已核验：新增两个 shared-object 子类注册 |
| V2 | `CCSPlayer::Precache` | `0x10406190` / `cs_player.cpp:1092...` | `0x1045c7b0` / 4126 | 已核验函数内引用：新增模型/音效/特效 precache |
| V3 | `HandleRadioAliasCommands` | `0x103f7df0` / `cs_player.cpp:10225-10358` | `0x10478a10` / 4000 | 已核验新增 4 个命令别名 |
| V4 | `CCSGameRules::LoadRoundDataInformation` | `0x10788160` / `cs_gamerules.cpp:13990...` | `0x1042f690` / 15332 | 已核验键名/schema 差异，控制流未逐行对齐 |
| V5 | `CCSGameRules::ScorePlayerKill` | `0x10798910` / `cs_gamerules.cpp:12050-12133` | `0x10428a20` / 4551 | 已核验新增 TDM 里程碑/事件逻辑，未逐行对齐 |

机器可读台账：`work\verified_diffs_round1.csv`。

## 二、V1 `CInventoryManager::Init`

2023 反编译（`decomp_candidates.txt:4185-4255`）显示 `Init` 依次注册 5 个 shared object 子类：

- `CEconItem`
- `CEconDefaultEquippedDefinitionInstanceClient`
- `CEconPersonaDataPublic`
- **`CEconAccountSeasonalOperationGS`**（decompile 首参 `0x29`）
- **`CEconQuestProgress`**（decompile 首参 `0x2e`）

2019 源码 `game\shared\econ\econ_item_inventory.cpp:303-323` 只注册前 3 个。`CEconAccountSeasonalOperationGS`、`CEconQuestProgress` 两个类名在 2019 源码全树搜索为 **0 命中**，所以这项不是只补两行宏就能编译，还得先补这两个 shared object 类的定义/构造/序列化。67 号 RTTI 差分没列出它们，可能是因为它们没有虚表/不在 RTTI 表；不能据此说 23 没有新增。

## 三、V2 `CCSPlayer::Precache`

2019 源码 `game\server\cstrike15\cs_player.cpp:1092` 为基准；2023 反编译 `decomp_candidates.txt:1-689`。

- 2019 该函数字符串引用 61 个；2023 为 107 个，多出 **46 个**函数内引用。
- 2023 增加了按条件进入的 precache 分支：
  - 某返回值 `==4` 时，直接 precache `models/player/custom_player/legacy/tm_phoenix_heavy.mdl`、`.../ctm_heavy.mdl`（2019 源码里这两个常量在 `cs_gamerules.cpp:2590/2594`，但 `Precache` 只在 cooperative 模式用 `g_pszHeavyPhoenixModel` 预载了 T 侧重甲模型）；
  - 某 ConVar/模式值 `==1` 时，precache 幽灵相关：`ghost_screenglow`、`ghost_player_whisps`、`SprayCan.ShakeGhost`、`SprayCan.PaintGhost`、`Player.GhostKnifeSwish`、`Player.GhostKnifeHit`、`Player.GhostTaserShoot`、`Player.BecomeGhost`、`Player.GhostIdle`、`models/ghost/ghost.mdl`、`models/player/zombie_ghost.mdl`；
  - 值 `==2` 时，precache `snow_hit_player_screeneffect`、`models/props/cs_office/Snowman_body.mdl`；
  - 另有 `player_ping`、`Survival.DropzonePullRipcord`、`Survival.ParachuteDeploy`，以及条件满足时的 `Survival.CreepDamage`、`danger_in_zone`、`zone_motes`（部分在 2019 函数已有，不全是新增）。
- 23 函数还新引用了 `Player.DeathFem`、`Survival.BumpMinePickUp`、`Survival.JumpAbility`、`Survival.LongJumpAbility`、`UI.PlayerPing`、`Felix.TDM_*` 一组音效，以及 `Attempting to precache model, but model name is NULL\n`、`Late precache of %s\n` 两个警告串。部分在本次反编译 grep 中未直接出现（可能经数据表/内联），仍需逐条核对调用点。
- 这些资源名有些在 2019 源码其他文件已经出现（例如幽灵音效在 shared/server 代码里、`zombie_ghost.mdl` 在 `cs_player.cpp:17718`），所以不是全新资源，**是该函数 2023 版新增/改变了预载位置与条件**。

## 四、V3 `HandleRadioAliasCommands`

2023 反编译（`decomp_candidates.txt:3776-4181`）对比 2019 源码 `cs_player.cpp:10225-10358`：

2019 的别名集合中没有以下 4 个分支，23 明确新增：

| 别名 | radio 事件索引 | 音效/标题串 |
|---|---:|---|
| `sorry` | `0x1b` | `Radio.Sorry` / `#Cstrike_TitlesTXT_Sorry` |
| `go_a` | `0x1c` | `Radio.GoA` / `#Cstrike_TitlesTXT_Go_A` |
| `go_b` | `0x1d` | `Radio.GoB` / `#Cstrike_TitlesTXT_Go_B` |
| `needrop` | `0x1e` | `Radio.NeedDrop` / `#Cstrike_TitlesTXT_Need_drop` |

23 里每个分支都经统一 helper 发 radio 事件并写 `player_radio` 游戏事件（userid + 索引）。2019 的旧别名实现是 `HandleMenu_Radio1/2/3` 调用；23 是否只是编译器内联/重构，本轮未完全逐行确认，**已确认的差异是上述 4 个新别名及它们的 radio 索引/串**。

## 五、V4 `CCSGameRules::LoadRoundDataInformation`

2023 反编译 `decomp_candidates.txt:693-3775`，2019 源码 `cs_gamerules.cpp:13990`。

- 2019 用键 `Timeouts/Terrorist`、`Timeouts/CT`（源码 14146-14147）；2023 改为/增加 `Timeouts/team1`、`Timeouts/team2`，并新读 `Timeouts/technical/team1`、`Timeouts/technical/team2`。
- 23 新增键：`History/LoserMostRecentTeam`、`Coaches/%u`、`enemy2Ks`、`exojump`。
- 23 新增 MatchStats/Totals 键：`UtilityCount`、`UtilitySuccesses`、`UtilityEnemies`、`FlashCount`、`FlashSuccesses`、`1v1Count`、`1v1Wins`、`1v2Count`、`1v2Wins`、`EntryCount`、`EntryWins` 等。2019 该函数已读 `Kills/Damage/EquipmentValue/KillReward/LiveTime/Deaths/Assists/HeadshotKills/Objective/CashEarned/UtilityDamage/EnemiesFlashed`（源码 14264-14275），因此这是**增量 stats schema**。
- 2019 无 `Coaches/%u`、`exojump`、`Timeouts/technical/*` 等串；这套差异关系到 round backup 的读写兼容，必须同时核对 23 的对应保存函数（StoreRoundDataInformation）与结构体字段。

## 六、V5 `CCSGameRules::ScorePlayerKill`

2023 反编译 `decomp_candidates.txt:4259-4810`（关键片段 4648-4788），2019 源码 `cs_gamerules.cpp:12050-12133`。

23 该函数新出现以下串，2019 同名函数中没有：

- TDM 里程碑/状态：`firstkill`、`halfway`、`lead`、`onefragleft`、`threefragsleft`、`tenfragsleft`、`OnARollBrag`、`WonRound`
- 事件/音效：`Intermission_TeamScore_Limit`、`Felix.TDM_pt_%s`、`Felix.TDM_et_%s`

反编译显示它按击杀数量差（1/3/10 等阈值）、半场分数和某 ConVar 计算后触发事件/音效。2019 源码 `OnARollBrag` 出现在 `cs_player.cpp:8472/18312`，不在 `ScorePlayerKill`；这是 23 新增到该函数的 TDM 行为。具体阈值变量/状态字段尚未全部还原。

## 七、质量审计：A 级里也有错配

93/94 号过度依赖「单条 unique 字符串」作为强证据，实测至少 3 个 `A_unique_string` 可疑：

- **`?BInitFromKV@CTimedItemRewardDefinition` → `0x106ad270`**：两侧仅共享 `criteria` 一个通用词，jaccard **0.0204**；23 函数实际字符串是 `response/rule/applycontext/stop_on_nonidle/...`，明显是 response-rules 一类代码，不是 timed reward 定义。本轮确认这是**假匹配**，已从差异候选中剔除。
- `DataMapInit<CBaseEntity>` → `0x1051ee70`：仅共享 `velocity`（jaccard 0.0051）
- `DataMapInit<CAI_AddOn>` → `0x105064e0`：仅共享 `Remove`（jaccard 0.0714）

这 3 个已写入 `work\suspect_seed_matches.csv`；剔除后的差异候选为 `work\server_2019_2023_string_delta_candidates_filtered.csv`（3,694 行）。正在传播链路使用过的这些种子也会给 D 级匹配带来少量噪声，后续匹配管线需要先排除/复核。建议：单条短通用串不得作为 A 级；后续加入 jaccard/字符串长度/分隔符/路径过滤。

## 八、下一步

1. 选定 x64 基线后，按 `verified_diffs_round1.csv` 开始回填。V1 需先补 `CEconAccountSeasonalOperationGS`/`CEconQuestProgress` 类定义；V2/V3 需要核对条件枚举与 radio 索引；V4 需要配对 Store 函数；V5 做完整控制流还原。
2. 完成剩余 A 级差异候选的核对（每项都留 evidence + 状态），形成按源文件聚合的 2023 差异台账。
3. 用质量过滤后的 2019 函数表/种子重跑匹配，排除假阳性，再考虑覆盖无字符串函数。
4. 客户端 `client.dll` 的同样核对尚未开始。

## 九、产物

- `work\decomp_candidates.txt`：5 个函数（含假匹配样本）的 2023 Ghidra 反编译
- `work\verified_diffs_round1.csv`：V1-V5 台账
- `work\suspect_seed_matches.csv`：3 个可疑种子
- `work\server_2019_2023_string_delta_candidates_filtered.csv`：剔除可疑种子后的差异候选
- 脚本：`scripts\audit_suspects.py`、`scripts\quality_audit.py`、`scripts\make_verified_diffs.py`、`scripts\candidate_strings.py`
