# 93 · 2019↔2023 server 函数级匹配（第一版）与字符串差异候选

- 日期：2026-12-15
- 目标：把 `92` 的 2019 符号参考接到 2023 server.dll 上，得到一份可复核的 2023 函数 → 2019 源码函数/源对象映射，并从匹配对中提取差异候选。
- 性质：只读二进制/源码；产物在本工作区。

## 一、输入

- 2019 参考：`work\server_19_x86_dbg.dll` + `work\server_19_x86_symbols.csv`（见 `92`）；函数入口由 map 的 `f` 标记符号给出。
- 2023：`D:\csgo23_baseline\orig_bin\csgo_bin\server.dll`（12,156,264 B，x86）。
- 2023 函数表：从既有 Ghidra 工程 `D:\ghidra_proj\csgo23` 的 `server.dll` 用 `ExportFuncs.java` 导出，**29,811 个函数**（`work\server23_ghidra_funcs.csv`，含大小）。

## 二、匹配方法

1. 对两侧每个函数做 capstone 指令边界反汇编，提取：
   - **字符串引用集**：指令中直接出现的 imm32/绝对内存地址，若落在 `.rdata`/`.data`（含 `_RDATA`）的 NUL 结尾可打印字符串起点，则记入函数字符串集；
   - **助记符序列哈希**：只保留 mnemonic 序列的 SHA1，用于辅助判定。
2. 以两侧共享字符串为锚点。锚点要求长度 ≥5 且 `df19≤8 && df23≤8`（df = 引用该字符串的函数数）；`df19=1 && df23=1` 的称为 unique 锚点。
3. 对候选对打分 `(存在 unique 锚点, unique 锚点数, 锚点数, jaccard, 助记符序列相等, 共享串数, 大小接近度)`；先做双向最近（mutual best），再贪心补齐，最后对无串函数做助记符哈希 1:1 补齐。
4. 2019 函数名用 VS 自带 `undname.exe` 反修饰，生成名称 overlay。

统计口径：2019 只取 `r54_serverobjs:` 对象（server/shared 等游戏代码，含 generated_proto）。

## 三、结果

- 2019 游戏函数 87,197 个，其中 9,472 个有字符串引用；2023 29,811 个函数中 7,162 个有字符串引用。
- 共享锚点串 9,921 个，其中 6,104 个是两侧都唯一的串。
- 候选对 6,855；双向匹配 3,511；贪心补齐 170；哈希 1:1 补齐 16。**总计 3,697 个一对一函数对**。
- 置信分层（`server23_name_overlay_from_19.csv` 的 `confidence` 列）：
  - `A_unique_string`：2,012
  - `A_hash_sequence`：17
  - `B_multi_anchor`：438
  - `C_single_anchor`：1,230
- 使用建议：A 级作为回填/命名的主证据；B 级需抽查；C 级只作线索，不能直接写成 2023 源码事实。
- 覆盖：3,697 / 87,197（2019 游戏函数 4.2%）；3,697 / 29,811（2023 函数 12.4%）。覆盖集中在带字符串的函数上。
- 匹配数 Top 源对象：`cs_player.cpp` 129、`cs_gamerules.cpp` 100、`cs_weapon_parse.cpp` 79、`econ_item_schema.cpp` 75、`triggers.cpp` 74、`baseentity.cpp` 73、`weapon_csbasegun.cpp` 69、`props.cpp` 61、`ai_basenpc.cpp` 57、`br_items.cpp` 51 等。

## 四、抽查验证

- `CBotManager::IsLineBlockedBySmoke`（2019 `0x107b78c0`，352 B）→ **2023 `0x10531cf0`**（275 B），共享串 `CBotManager::IsLineBlockedBySmoke`。23 侧 2023 函数定名表 v3 也确认该地址字符串就是它；并且 23 侧另有 `0x10531b50` = `CBotManager::IsVisibleThroughSmoke`，对应 71 号报告的独立函数，不冲突。
- `CBaseCombatCharacter::GiveAmmo(int,char const*,bool)`（2019 `0x104caf80`，80 B）→ **2023 `0x101ded50`**（73 B），共享串 `ERROR: Attempting to give unknown ammo type (%s)\n`。
- `CBaseCombatCharacter::GiveAmmo(int,int,bool)`（2019 `0x104cafd0`，192 B）→ **2023 `0x101decb0`**（159 B），共享串 `BaseCombatCharacter.AmmoPickup`（该对为 C 级单锚点）。
- 这组结果也与 90 号报告里把 `0x101decb0` 叫 AddAmmo、`0x101ded50` 叫 GiveAmmo 的旧称呼形成对照：函数确实存在且字符串匹配一致，但 90 的“AddAmmo/GiveAmmo”命名还需按下轮差异回填再核。

## 五、字符串差异候选（不是最终行为结论）

在 3,697 个匹配对里，去掉路径/源码文件名类字符串后比较两侧字符串集：

- 无差异：3,117 对；
- 有 **23 独有**字符串：424 对（其中 A 级 260 对）；
- 有 **19 独有**字符串：210 对（其中 A 级 162 对）。

产物 `server_2019_2023_string_delta_candidates.csv`。值得优先验证的高置信样例：

| 2019 函数 | 2019 VA / size | 2023 VA / size | 23 独有串样例 |
|---|---:|---:|---|
| `CCSPlayer::Precache` | `0x10406190` / 1088 | `0x1045c7b0` / 4126 | `models/player/custom_player/legacy/tm_phoenix_heavy.mdl`、`Snowman_body.mdl`、`zombie_ghost.mdl`、`snow_hit_player_screeneffect` |
| `CCSGameRules::LoadRoundDataInformation` | `0x10788160` / 5856 | `0x1042f690` / 15332 | `MatchStats/Totals/UtilitySuccesses`、`FlashSuccesses`、`UtilityEnemies`、`History/LoserMostRecentTeam`；19 独有 `Timeouts/Terrorist`、`Timeouts/CT` |
| `CCSPlayer::HandleRadioAliasCommands` | `0x103f7df0` / 3600 | `0x10478a10` / 4000 | `#Cstrike_TitlesTXT_Hold_this_position`、`#Cstrike_TitlesTXT_Team_fall_back`、`Follow_me` 等 |
| `CInventoryManager::Init` | `0x106bbce0` / 112 | `0x105ca0d0` / 372 | `BuildCacheSubscribed(CEconAccountSeasonalOperationGS)`、`BuildCacheSubscribed(CEconQuestProgress)`、`Create(CEconQuestProgress)` |
| `CCSGameRules::ScorePlayerKill` | `0x10798910` / 1024 | `0x10428a20` / 4551 | `Intermission_TeamScore_Limit`、`threefragsleft`、`OnARollBrag` 等 |

这些只能先当“差异候选”：字符串差异可能来自编译器内联、块重排或字符串被其他地方合并，不必然等于源码头文件级行为变化。下一轮须逐项用 2019 源码对应文件、2023 反编译和调用点核对。

## 六、局限与下一步

1. 2019 侧函数大小来自 MAP 的 `f` 符号到下一个符号的间隔（不是 PDB 函数记录的精确长度），可能含 padding/内联别名；需要后续用 PDB 函数记录或 `f` 符号 + 地址区间清洗。
2. 两个二进制来自不同构建（2019 参考是 MSVC 14.44 自建、带 83 个 stub；2023 是 Valve 原版），助记符序列完全一致只有 17/3697；**不能把哈希不等直接当成行为差异**，旧的“hash mismatch = changed”清单已删除。
3. 只覆盖有特征字符串的函数；无字符串函数和大量小函数仍未匹配。下一阶段用调用图/结构相似度（Ghidra Version Tracking/BSim 或自建 callee 特征传播）扩覆盖。
4. 下一步优先从 `server_2019_2023_string_delta_candidates.csv` 的 A 级、字符串差异多的函数开始，回填 2019 源码副本；同时继续按 19 源文件聚合差异（例如 `cs_player.cpp`、`cs_gamerules.cpp`、`econ_item_schema.cpp`）。
5. 客户端 `client.dll` 的同样匹配尚未做；完成 server 后再扩展。

## 七、产物

- `work\server23_ghidra_funcs.csv`：2023 Ghidra 函数表（29,811）
- `work\server23_name_overlay_from_19.csv`：**2023 函数 → 2019 函数名/源对象 overlay（3,697 行，带置信级和反修饰名）**
- `work\server_2019_2023_func_matches.csv`：匹配明细与证据
- `work\server_2019_2023_string_delta_candidates.csv`：字符串差异候选
- `work\server_match_stats.json`：统计
- 脚本：`scripts\build_func_tables.py`、`scripts\extract_features.py`、`scripts\match_functions.py`、`scripts\build_overlay.py`、`scripts\string_delta.py`
