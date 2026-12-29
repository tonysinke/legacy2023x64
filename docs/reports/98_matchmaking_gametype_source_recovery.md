# 98 · 2023 `UTIL_GenerateMMGameType` 源码恢复（C4 第一阶段）

> 更新（报告 104）：该源码已并入工作副本并通过 VS2022/v143 `client_panorama` 全量构建；重建客户端在 `-insecure` 主菜单和 `de_dust2` 测试中 `Cannot queue for match on unknown game mode` 由 866 条降为 0。

- 日期：2026-12-15
- 依据：2023 官方 `client.dll` / `client_panorama.dll`、Ghidra 工程 `D:\ghidra_proj\csgo23_client`（程序 `client.dll`）、2019 泄漏源 `cstrike15_matchmaking_utils.cpp` 与 `cstrike15_gcconstants.h`、报告 96/97
- 结论：**泄漏源码中被删成空实现的 `UTIL_GenerateMMGameType` 已从 2023 二进制恢复为可编译的 C++ 实现**。11 个游戏模式映射、6 组 map-group token/位掩码和 Skirmish 动态查找均已恢复；73 个 token/mask 与 2023 反编译逐项一致，162 项本地单元测试通过。**尚未并入 x64 工程并重新编译**，当前测试客户端仍使用旧 stub（866 次 `Cannot queue...` 告警仍在），所以本轮属于源码恢复与逻辑验证，不是实机功能验收。

## 一、定位 2023 实现

- 官方 2023 `csgo\bin\client.dll` 中存在字符串 `Cannot queue for match on unknown game mode`：
  - 字符串 VA：`0x10bc5178`（文件偏移 `0xbc3b78`）；
  - 唯一绝对地址引用：`0x1029709f`（RVA `0x29709f`），位于函数 `FUN_10296580` @ `0x10296580` 内。
- 官方 `client_panorama.dll` 中同一字符串位于 VA `0x10b1d0b0`，引用在 `0x10276d58`，作为交叉验证；两份客户端的逻辑一致。
- 使用 `csgo23_client` 项目的 `DecompileAddrs.java` 脚本（High 令牌下运行，脚本通过 `-readOnly` 访问工程）反编译：
  - `FUN_10296580`：目标 `UTIL_GenerateMMGameType`；
  - `FUN_10296440`：游戏模式映射 helper；
  - `FUN_10ac8fc0`：大小写不敏感子串检索（`V_stristr` 语义）；
  - `FUN_109962c0`：`V_stricmp`；
  - `FUN_10996420`：`StringAfterPrefix`；
  - `FUN_101c6d20`：逗号分隔字符串列表构造函数（`CSplitString` 语义）；
  - `FUN_10712740` / `FUN_1070b320`：物品 schema 单例与按名称的 Skirmish 定义查找。

反编译产物：

- `work\client_matchmaking_decomp.txt`：目标函数 `FUN_10296580`；
- `work\client_matchmaking_helpers_decomp.txt`：模式映射/字符串检索/拆分 helper；
- `work\client_matchmaking_skirmish_helpers_decomp.txt`：`V_stricmp` / `StringAfterPrefix` / schema 查找等 helper；
- 复现脚本：`work\ghidra_decompile_matchmaking*.bat`。

## 二、恢复出的 2023 行为

### 2.1 模式映射

`FUN_10296440` 的 11 次比较字符串按顺序为：

```text
gungameprogressive, gungametrbomb, deathmatch, casual, competitive,
cooperative, coopmission, scrimcomp2v2, scrimcomp5v5, skirmish, survival
```

对应输出枚举值依次为 4、5、6、7、8、9、9、10、11、12、13，与 2019 `cstrike15_gcgamemodes.inc` 的 11 项完全一致（包括 `cooperative`/`coopmission` 共用枚举 9）。因此目标函数继续复用 2019 已存在的 `UTIL_GenerateMMGame`，没有新增游戏模式。

### 2.2 map-group 分支

目标函数先调用模式映射；失败时打印 `Cannot queue for match on unknown game mode: %s\n` 并返回 false。随后按 `eMatchmakingGame` 处理 map group：

| 游戏模式（枚举值） | 2023 行为 |
|---|---|
| ArmsRace (4) | 检查 AR token；若全不匹配则默认 `0x20af`，提前返回 true |
| Demolition (5) | 检查 DEMO token；若全不匹配则默认 `0xa02d`，提前返回 true |
| Deathmatch (6) / ClassicCasual (7) | 检查 24 个 token（含 `mg_casualdelta`、`mg_casualsigma`、`mg_hostage`、`mg_dust247` 及 `mg_lobby_mapveto`）；无默认组 |
| ClassicCompetitive (8) / ScrimComp5v5 (11) | 检查 20 个 token（不含 6/7 的四个 aggregate token）；含 `mg_lobby_mapveto`；无默认组 |
| Cooperative (9) | map group 直接取 `questId` |
| ScrimComp2v2 (10) | 检查 12 个 Wingman token（含 `mg_de_boyard`/`mg_de_chalice`/`mg_de_prime`/`mg_de_blagai`） |
| Skirmish (12) | 按 `,` 拆分 pchMapGroup；每项用 `StringAfterPrefix(..., "mg_skirmish_")` 取后缀，调用 `GetItemSchema()->GetSkirmishModeDefinitionByName()`；若找到定义，置位 `1 << ((id-1) & 0x1f)` |
| Survival (13) | 检查 4 个 Danger Zone token（`mg_dz_blacksite`/`mg_dz_vineyard`/`mg_dz_sirocco`/`mg_dz_ember`） |

其余规则：

- 所有 map token 的检查都是 `V_stristr` 大小写不敏感子串，然后检查 token 后一个字符是否是 `\0` 或 `,`（原实现不检查前边界）；`mg_lobby_mapveto` 的位是 `0x20000`。
- 除 ArmsRace/Demolition 的默认提前返回外，最后统一判断：若 `mapgroup == 0 && mapGroupRequired`，打印 `Cannot queue for match on unknown mapgroup: %s\n` 并返回 false；否则返回 true。
- 未识别的游戏模式走 default 分支，打印未知游戏模式警告并返回 false。

2023 与 2019 map-group 枚举的差异（目标函数直接给出）：

- 6/7 使用的 aggregate 值：`mg_casualdelta` = `0x8030`、`mg_casualsigma` = `0x1000c8`、`mg_hostage` = `0x300`；8/11 不检查这四个 aggregate token。
- 2023 新 map token/位：`mg_ar_lunacy`=0x80、`mg_de_ancient`=0x8、`mg_de_breach`=0x4000、`mg_de_anubis`=0x8000、`mg_de_tuscan`=0x10000、`mg_lobby_mapveto`=0x20000、`mg_de_boyard`=0x400、`mg_de_chalice`=0x800、`mg_de_prime`=0x100、`mg_de_blagai`=0x200、`mg_dz_vineyard`=0x100、`mg_dz_sirocco`=0x2、`mg_dz_ember`=0x200。
- 2019 `cstrike15_gcconstants.h` 没有这些新 token 的枚举项；候选源码暂用函数内原始位掩码并加注释，后续完整恢复 2023 头文件时再补枚举名。

### 2.3 Skirmish 的 2019 源接口对应

- `FUN_109962c0` 为大小写不敏感比较，语义与 2019 `V_stricmp` 一致；
- `FUN_10996420` 接收字符串与前缀，返回前缀后的指针；2019 `StringAfterPrefix` 的实现也是大小写不敏感（`src\tier1\strtools.cpp:456`）；
- 调用点把 `pchMapGroup` 和 `","` 传给 `FUN_101c6d20`，对应 `CSplitString(pchMapGroup, ",")`；
- `FUN_10712740` 返回物品 schema 单例，`FUN_1070b320` 按名称遍历并返回 `CSkirmishModeDefinition*`；2019 `CSkirmishModeDefinition::GetID()` 位于对象首字段，`GetSkirmishModeDefinitionByName` 已存在（`econ_item_schema.cpp:9270`）；
- 位运算 `1 << ((id-1) & 0x1f)` 与 2019 `cstrike15_gcconstants.h:443-469` 的“skirmish id-1 对应位”注释一致。

## 三、源码候选与验证

- 候选源码：`work\src_recon\cstrike15_matchmaking_utils.cpp`
  - 原文件备份：`work\src_recon\cstrike15_matchmaking_utils.orig.cpp`
  - 对快照源路径的补丁：`work\src_recon\cstrike15_matchmaking_utils_2023.patch`（235 行 diff）
  - 新增包含：`game_item_schema.h`、`tier1/strtools.h`、`tier1/utlvector.h`。
  - 函数体使用静态 token 表 + 单个检索 helper；`UTIL_GenerateMMGame` 保持不变。
- 该候选源码使用 mock 头文件编译成独立测试（不依赖完整游戏工程）：
  - 测试目录：`work\src_recon\test\`
  - 命令：`work\src_recon\test\build_test.cmd`
  - 结果：**162 checks, 0 failures, PASS**（C++14，VS2022 cl.exe）；
  - 覆盖：11 个模式映射；AR/DEMO/Deathmatch/Casual/Competitive/Scrim5v5/Cooperative/Scrim2v2/Skirmish/Survival 分支；默认 AR/DEMO 组；未知游戏模式；未知 mapgroup（required=true/false）；token 后缀边界；questId 路径；Skirmish 前缀/ID→bit/未知 Skirmish 名称。
  - 测试输出：`work\src_recon\test\unit_test_output.txt`。
- 独立表校验：`scripts\verify_source_matchmaking_tables.py` 从 2023 反编译文本提取 token/mask，与候选源码的 6 个表逐项比较：
  - AR 7、DEMO 6、Deathmatch/Casual 24、Competitive/Scrim5v5 20、Scrim2v2 12、Survival 4；
  - 共 73 项，缺失 0、多余 0，`ALL_TABLES_MATCH`。
- 2023 未实现被误当已实现：当前 `game\csgo\bin\x64\client_panorama.dll` 仍是旧 stub（只含 `Cannot queue for match on unknown game mode`，不含 `Cannot queue for match on unknown mapgroup` 或任何 2023 map token 字符串）。因此当前实机仍会出现 866 次 `Cannot queue...`，需先完成 C1 集成/重建后再验证。

## 四、集成与后续

1. 将候选源码/补丁并入 x64 客户端的 `src\game\shared\cstrike15\cstrike15_matchmaking_utils.cpp`（工作区策略下目前只暂存候选与 patch，未修改快照源树）。
2. 按 C1 重建 `client_panorama.dll` 及 server 侧使用该共享代码的模块；当前环境缺少 VS2015 v140 工具集，C1 需要先解决干净构建工具链。
3. 重建后重新跑主菜单启动，确认 866 次 `Cannot queue for match on unknown game mode` 是否消失；若仍有告警，检查 `mm_title_gamesettingsmgr.cpp` 的副本调用或其他 mode/mapgroup 输入。
4. 后续补齐 2023 `cstrike15_gcconstants.h` 的新 map-group 枚举名、更多缺失函数和 2023 行为差异。目标保持 active。

## 五、产物

- 反编译：`work\client_matchmaking_decomp.txt`、`work\client_matchmaking_helpers_decomp.txt`、`work\client_matchmaking_skirmish_helpers_decomp.txt`
- 源码：`work\src_recon\cstrike15_matchmaking_utils.cpp`、`work\src_recon\cstrike15_matchmaking_utils.orig.cpp`、`work\src_recon\cstrike15_matchmaking_utils_2023.patch`
- 测试：`work\src_recon\test\test_main.cpp`、`work\src_recon\test\unit_test_output.txt`、`work\src_recon\test\build_test.cmd`
- 校验脚本：`work\ghidra_decompile_matchmaking*.bat`、`scripts\verify_2023_matchmaking_tables.py`、`scripts\verify_source_matchmaking_tables.py`
