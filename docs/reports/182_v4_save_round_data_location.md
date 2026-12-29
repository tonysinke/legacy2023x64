# 182 · V4 前置：2023 `SaveRoundDataInformation` 定位与 key schema

- 日期：2026-12-16
- 关联：报告 95（V4 `LoadRoundDataInformation` 差异）
- 状态：**已定位 2023 `SaveRoundDataInformation`（VA `0x10433B30`）并提取其完整 key schema；当前 2019 源码该函数为空 stub，V4 的保存侧尚未重建。**

## 一、函数定位

- 2023 `LoadRoundDataInformation`：VA `0x1042F690`，大小 15332 字节。
- 2023 `SaveRoundDataInformation`：VA **`0x10433B30`**，大小 10111 字节，函数签名反编译为：
  `void __thiscall FUN_10433b30(int param_1, char *param_2)`，对应源码
  `void CCSGameRules::SaveRoundDataInformation( char const *szFilenameOverride )`。
- 定位方法：用正确的字符串 RVA 扫描 2023 `server.dll` `.text` 中
  `History/LoserMostRecentTeam`、`Timeouts/team1`、`Timeouts/team2`、
  `Timeouts/technical/team1`、`Coaches/%u` 的引用，得到两个函数：
  - `0x1042F690`（Load）
  - `0x10433B30`（Save）
- 当前 2019 泄漏源码（包括 `links\2019_src\...\cs_gamerules.cpp` 和工作区副本）
  `SaveRoundDataInformation` 均为：
  ```cpp
  void CCSGameRules::SaveRoundDataInformation( char const *szFilenameOverride )
  {
      /** Removed for partner depot **/
  }
  ```
  因此当前源码无法生成 round backup；V4 若只改 Load 会继续与保存侧不对称。

## 二、2023 Save 的 key schema（反编译提取）

顶层元数据/比分：

```text
SaveFile
%04u-%02u-%02u %02u:%02u:%02u
timestamp
team1
team2
round
FirstHalfScore/team1, FirstHalfScore/team2
SecondHalfScore/team1, SecondHalfScore/team2
OvertimeScore/team1, OvertimeScore/team2
OvertimeScore/OvertimeID
```

历史/回合/暂停/教练：

```text
History/NumConsecutiveTerroristLoses
History/NumConsecutiveCTLoses
History/ExtraAccountTerrorist
History/ExtraAccountCT
History/LoserBonus
History/LoserMostRecentTeam
History/HostageSpawnIndices
RoundResults/round%d
PlayersAliveT/round%d
PlayersAliveCT/round%d
Timeouts/team1, Timeouts/team2
Timeouts/technical/team1, Timeouts/technical/team2
Coaches/%u
PlayersOnTeam%d/%u
```

玩家字段：

```text
kills, assists, deaths, score
enemyKs, enemyHSs, enemy2Ks, enemy3Ks, enemy4Ks, enemy5Ks, enemyKAg
enemyDamageDealt, firstKs, clutchKs
kills_weapon_pistol, kills_weapon_sniper
roundsWon
helmet, heavyassaultsuit, exojump, armor, defusekit
Items
```

MatchStats 每回合/合计：

```text
MatchStats/Kills/round%d
MatchStats/Damage/round%d
MatchStats/EquipmentValue/round%d
MatchStats/MoneySaved/round%d
MatchStats/KillReward/round%d
MatchStats/LiveTime/round%d
MatchStats/Deaths/round%d
MatchStats/Assists/round%d
MatchStats/HeadShotKills/round%d
MatchStats/Objective/round%d
MatchStats/CashEarned/round%d
MatchStats/UtilityDamage/round%d
MatchStats/EnemiesFlashed/round%d
WeaponPurchases/DefIndex_%d
MatchStats/Totals/Kills
MatchStats/Totals/Damage
MatchStats/Totals/EquipmentValue
MatchStats/Totals/KillReward
MatchStats/Totals/LiveTime
MatchStats/Totals/Deaths
MatchStats/Totals/Assists
MatchStats/Totals/HeadshotKills
MatchStats/Totals/Objective
MatchStats/Totals/CashEarned
MatchStats/Totals/UtilityDamage
MatchStats/Totals/UtilityCount
MatchStats/Totals/UtilitySuccesses
MatchStats/Totals/UtilityEnemies
MatchStats/Totals/FlashCount
MatchStats/Totals/FlashSuccesses
MatchStats/Totals/EnemiesFlashed
MatchStats/Totals/1v1Count
MatchStats/Totals/1v1Wins
MatchStats/Totals/1v2Count
MatchStats/Totals/1v2Wins
MatchStats/Totals/EntryCount
MatchStats/Totals/EntryWins
ItemCooldown/heavyassaultsuit
```

其他：

```text
sv_mmqueue_reservation
FCVAR_NEVER_AS_STRING
%prefix%, %04u%02u%02u, %date%, %02u%02u%02u, %time%
%round%, %score1%, %score2%, %team1%, %team2%, %map%
NULL, disconnected
```

## 三、对 V4 的影响

- 之前报告 95 的 V4 差异（`Timeouts/team1/team2`、`Timeouts/technical/*`、
  `History/LoserMostRecentTeam`、`Coaches/%u`、`enemy2Ks`、`exojump`、
  `UtilityCount`/`Flash*`/`1v1*`/`1v2*`/`Entry*` 等）在保存侧同样存在。
- 当前 `SaveRoundDataInformation` 是空函数，意味着这些保存路径全部缺失；
  需要一边重建 Save，一边补齐 `CCSGameRules`/`CCSPlayer` 的新字段，才能做完整 V4。
- 2023 Save 的字符串证据与报告 95/100 中的 Load schema 互相对应，未见额外未记录 key。

## 四、产物与边界

- 反编译产物：
  - `work\save_round_real_decomp.txt`（2023 Save 完整反编译，约 72 KB 文本）
  - `work\save_round_strings.txt`（105 条唯一字符串）
- 定位用脚本/地址：
  - `scripts\extract_decomp_strings.py`
  - 2023 Save VA `0x10433B30`，Load VA `0x1042F690`
- 本轮未修改源码、未重建 server；下一步应基于该反编译重建
  `SaveRoundDataInformation` 并新增所需结构字段。目标保持 active。
