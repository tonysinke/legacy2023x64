# 143 · V28 候选：`TeamCashAward::BONUS_SHORTHANDED` 枚举/cvar/token（阶段性）

- 日期：2026-12-15
- 关联：报告 99（候选质量审计）、报告 141（57 个缺失 cvar）
- 状态：**已添加 2023 shorthanded bonus 的枚举、cvar、取值 case 与 AddTeamAccount token；生产方奖励逻辑尚未实现。**

## 一、候选与证据

- 候选：2023 `CCSGameRules::AddTeamAccount` `0x10441a80`（1472 字节），
  2019 `0x10770550`（2720 字节），缺失字符串
  `#Team_Cash_Award_Bonus_Shorthanded`。
- 2023 白名单还暴露缺失 cvar `cash_team_bonus_shorthanded`。从 2023
  `server.dll` 原始初始化指令提取：
  - 默认值 `"0"`；
  - flags 立即数 `0x82100` = `FCVAR_REPLICATED | FCVAR_RELEASE | FCVAR_NOTIFY`。
- 2023 `AddTeamAccount`（reason 19 / 0x13）使用
  `#Team_Cash_Award_Bonus_Shorthanded`。
- 另已定位 2023 shorthanded bonus 生产函数 `0x1041ebf0`：它使用
  `AddTeamAccount(team, 0x13, amount, 0)`，并伴随
  `#Notice_Bonus_Shorthanded_Eligibility(_Single)`、`#Notice_Bonus_Enemy_Team`
  等提示；该生产函数及结算/资格判断本轮**未实现**。

## 二、改动

1. `shared\cstrike15\cs_gamerules.h`：`TeamCashAward::Type` 末尾新增
   `BONUS_SHORTHANDED`。
2. `shared\cstrike15\cs_gamerules.cpp`：
   - 新增 `ConVar cash_team_bonus_shorthanded`，默认 `"0"`，flags 与同类
     cash_team_* cvar 一致；
   - `TeamCashAwardValue` 新增 `BONUS_SHORTHANDED` 返回
     `cash_team_bonus_shorthanded.GetInt()`；
   - `AddTeamAccount` 新增
     `#Team_Cash_Award_Bonus_Shorthanded` token 分支。

补丁：`work\src_backfill\v28_shorthanded_cvar_enum_token.patch`

## 三、构建与验证

- v143 server 构建成功：`SERVER_EXIT=0`，0 个 error；`cs_gamerules.cpp` 重编。
- 新 `server.dll`：13,132,288 字节，SHA-256
  `385bd3ba600f3f4c9e7949848c064917f020c6628371dd5f435e6fa3319a5d56`。
- 上一版 `server.dll`（`1598138a...`，13,132,288 字节）已备份为
  `csgo\bin\x64\server.dll.bak_preV28Shorthanded_20261215`。
- DLL 字符串计数：
  - `cash_team_bonus_shorthanded` 旧=0 → 新=1；
  - `#Team_Cash_Award_Bonus_Shorthanded` 旧=0 → 新=1。
- 本地 `de_dust2` 40 秒进图存活；`Engine Error`=0、`Late precache`=0；
  `Failed to load models` 保持 2；`PrecacheScriptSound` 保持 3；无崩溃事件。
- 白名单缺失 cvar 警告：59 条 / 57 个唯一 → **58 条 / 56 个唯一**，
  `cash_team_bonus_shorthanded` 不再缺失。

## 四、边界/后续

- 仅登记 cvar、枚举、取值与 token；没有实现 `0x1041ebf0` 的 shorthanded
  bonus 生产/发放逻辑，因此不会实际发放该奖金，token 分支当前也不会被命中。
- 资格判断、结算金额、`#Notice_Bonus_*` 提示与 UI 本地化尚未回填，后续单独处理。
- 官方安装、VPK、`vmtcache.txt` 未改；无残留游戏进程。
- 目标“23版x64源码层补齐”仍未完成，保持 active。

## 五、产物

- `work\src_backfill\v28_shorthanded_cvar_enum_token.patch`
- `work\src_backfill\cs_gamerules.h.origV28`
- `work\src_backfill\cs_gamerules.cpp.origV28`
- `work\x64test\v28_shorthanded\server.dll`、`server.pdb`、`server_build.log`
- `work\x64test\v28_shorthanded\client_console_v28_local_20261215.log`
- `work\x64test\v28_shorthanded\v28_shorthanded_evidence.txt`
