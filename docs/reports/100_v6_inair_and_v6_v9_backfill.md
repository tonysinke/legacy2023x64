# 100 · V6 `inair` 结案与 V6/V9 源码回填（工作区阶段）

> 更新（报告 101）：V6/V9 回填副本已通过 VS2022 v143 的单文件编译（`cl /c`，无链接、无 PCH、无运行时验证），对象中已确认 `stomp_damage`/`sv_game_mode_flags` 存在、`inair`/旧日志格式不存在。详见 [reports/101_vs2022_compile_validation_v6_v9.md](101_vs2022_compile_validation_v6_v9.md)。

- 日期：2026-12-15
- 依据：2023 官方 `server.dll`/`client.dll` 等二进制、2023 `CreateWeaponKillGameEvent`/`ApplyGameSettings` 反编译、当前 2019 源工作副本
- 状态：**已生成 V6、V9 的工作区源码回填副本与补丁；未并入 `2023_port` 快照，未编译，也未做运行时验证。**

## 一、结论

1. **V6 `inair` 已结案**：2023 官方安装与基线目录中的 DLL/EXE 均不含 `inair` 字符串；2023 `CreateWeaponKillGameEvent` 反编译也没有设置 `inair`。当前 x64 测试运行里的 `inair` 来自移植源码编译产物，不是 2023 原始行为。因此回填 2023 行为时应删除该块。
2. **V6 `stomp_damage` 条件已映射**：2023 在 `pInflictor == pScorer` 分支中，当游戏类型为 `CS_GameType_FreeForAll`（6）、游戏模式为 `CS_GameMode::FreeForAll_Survival`（0）且伤害类型包含 `DMG_FALL`（0x20）时，把武器名设为 `stomp_damage`。已按此生成 V6 的部分回填。
3. **V9 已回填**：`CServerGameDLL::ApplyGameSettings` 已加入 `game/gamemodeflags` → `sv_game_mode_flags %d` 命令，并把日志改为带命令字节数的格式。
4. **V6 仍标记为部分回填**：2023 反编译中还有至少一个未对齐的数值型 attacker 回退逻辑（`diff_round2_decomp.txt:445-448`），需要后续逐行映射后再宣称 V6 完整。

## 二、`inair` 证据

扫描范围：

- 官方 `D:\steam\steamapps\common\csgo legacy\bin`
- 官方 `D:\steam\steamapps\common\csgo legacy\csgo\bin`
- 官方 `D:\steam\steamapps\common\csgo legacy\csgo\resource`、`scripts`（文本扩展）
- 基线 `D:\csgo23_baseline\orig_bin`
- 工作区 `work\x64test`（用于对照移植源码的编译产物）

结果：

- 2023 官方 `client.dll`、`client_panorama.dll`、`server.dll` 均存在 `stomp_damage` 字符串。
- **2023 官方以上二进制均不存在 `inair\0` 字符串。**
- `inair` 只出现在 `work\x64test\csgo\bin\x64\client_panorama.dll` 与 `server.dll`，这两个 DLL 是由当前移植源构建的测试产物。
- 2023 `CreateWeaponKillGameEvent` 反编译（`work\diff_round2_decomp.txt:380-594`）在 `attackerblind` 之后直接进入事件返回，没有 `inair` 设置。

限制：未展开官方全部 VPK 检查事件资源定义；但 setter 侧（server 端 `SetBool("inair", ...)`）在 2023 二进制和反编译中均不存在，足以否定它在 2023 server 中的设置行为。

## 三、V6 回填内容

文件：

- 原始：`work\src_backfill\cs_gamerules.cpp.orig`
- 回填：`work\src_backfill\cs_gamerules.cpp`
- 补丁：`work\src_backfill\cs_gamerules.cpp.patch`

改动一：在 `CCSGameRules::CreateWeaponKillGameEvent` 的 `pInflictor == pScorer` 分支中加入 2023 `stomp_damage` 条件：

```cpp
if ( g_pGameTypes->GetCurrentGameType() == CS_GameType_FreeForAll &&
     g_pGameTypes->GetCurrentGameMode() == CS_GameMode::FreeForAll_Survival &&
     ( info.GetDamageType() & DMG_FALL ) )
{
    killer_weapon_name = "stomp_damage";
}
else
{
    // 原有 hitscan weapon / econ item view 逻辑
}
```

映射依据：

- `CS_GameType_FreeForAll = 6`（`gametypes.h:38`）
- `CS_GameMode::FreeForAll_Survival = 0`（`gametypes.h:100`）
- `DMG_FALL = 1 << 5 = 0x20`（`shareddefs.h:462`）
- 2023 反编译条件为 game type 返回 6、game mode 返回 0、`param_3 + 0x3c` 的 `0x20` 位（`diff_round2_decomp.txt:488-493`）
- `cs_gamerules.cpp` 已包含 `gametypes.h`，并在既有函数中使用 `g_pGameTypes->GetCurrentGameType()` 和 `GetCurrentGameMode()`（如 1212、4887 行），API 与类型匹配。

改动二：删除原 `CreateWeaponKillGameEvent` 中设置 `inair` 的整段 ground-flag 逻辑（原 `cs_gamerules.cpp:6489-6504`）。

验证：

- 回填后 `stomp_damage` 出现 1 次、`inair` 出现 0 次、`killer_weapon_name = "stomp_damage"` 出现 1 次。
- 补丁只包含预期的两处 hunk（`cs_gamerules.cpp.patch:3-31`、`32-55`）。
- 尚未编译；V6 仍有未对齐的数值回退逻辑，状态为 `staged_partial`。

## 四、V9 回填内容

文件：

- 原始：`work\src_backfill\cs_gameinterface.cpp.orig`
- 回填：`work\src_backfill\cs_gameinterface.cpp`
- 补丁：`work\src_backfill\cs_gameinterface.cpp.patch`

改动：

```cpp
command.AppendFormat( "sv_skirmish_id %d\n", iSkirmish );
int iGameModeFlags = pKV->GetInt( "game/gamemodeflags", 0 );
command.AppendFormat( "sv_game_mode_flags %d\n", iGameModeFlags );
```

以及：

```cpp
Warning( "Executing server command (%u bytes):\n%s\n---\n",
         ( unsigned int )command.Length(), command.Access() );
```

映射依据：

- 2023 反编译在 `sv_skirmish_id` 后读取 `game/gamemodeflags` 并追加 `sv_game_mode_flags %d\n`（`work\diff_round2b_decomp.txt:134-136`）。
- 2023 日志格式包含命令字节数，使用命令字符串长度与数据指针（同文件 148-149 行）。
- 当前命令对象为 `CFmtStr`，其 `Length()` 在 `public\tier1\fmtstr.h:167` 返回 `m_nLength`；`Access()` 仍用于字符串指针。
- 该文件含非 UTF-8 字节（位置 22 的 0xA9），回填副本以原始字节方式保存，未改动其他非 ASCII 内容。

验证：

- 回填后 `game/gamemodeflags`、`sv_game_mode_flags`、`Executing server command (%u bytes)` 各出现 1 次；旧日志字符串出现 0 次。
- 补丁为 ASCII 安全文本（`cs_gameinterface.cpp.patch`，2 个 hunk），尚未编译。状态为 `staged_complete`。

## 五、验证边界

- 本轮验证是反编译对照、字节/字符串检查和补丁审阅，不是编译或运行时验证。
- 当前主机仍无 VS2015/v140 工具链；C1 干净构建和将补丁并入 `2023_port` 工作副本留待后续。官方安装、`2023_port` 快照和原 2019 源码均未修改。

## 六、下一步

1. 将 `work\src_backfill` 的 V6/V9 副本并入源码工作副本，解决 C1 构建后做编译与运行时验证。
2. 继续回填 V7（MyTouch）、V8（OnPlayerKilled）、V10（CSWeaponDrop）；其中 V6 还需核对 `diff_round2_decomp.txt:445-448` 的未对齐数值回退。
3. 按报告 99 的建议，以当前快照源重算候选字符串差，并继续 V11+ 差异核对。

## 七、产物

- `work\src_backfill\cs_gamerules.cpp`、`.orig`、`.patch`
- `work\src_backfill\cs_gameinterface.cpp`、`.orig`、`.patch`
- `work\src_backfill\backfill_round3.csv`
- `work\src_backfill\inair_search_2023.txt`
- 证据：`work\diff_round2_decomp.txt`、`work\diff_round2b_decomp.txt`

目标保持 active；V6 仍为部分回填，整体 2023 源码/x64 目标尚未完成。
