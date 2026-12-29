# 101 · VS2022 v143 单文件编译验证（V6/V9 回填）

> 更新（报告 102）：两份回填对象已增量重链接进 x64 `server.dll`，并由 `srcds_x64` 加载到 `de_dust2` 启动阶段；原始与候选启动 stdout 完全一致。详见 [reports/102_v6_v9_relink_and_srcds_smoke.md](102_v6_v9_relink_and_srcds_smoke.md)。

- 日期：2026-12-15
- 关联：报告 100 的 V6/V9 回填写入；C1 构建工具链
- 状态：**V6、V9 回填副本已通过 VS2022 v143 的单文件编译（/c，无链接、无 PCH、无运行时验证）。**

## 一、背景与目的

现有构建助手 `tools\build_x64.cmd` 需要 VS2015/vcvars、平台工具集 `v140` 和仓库自带 `_vctargets`；本机只有 VS2022 Build Tools：

- VS2022 Build Tools 17.14.45（MSVC 14.44.35207）
- Windows SDK 10.0.19041 / 10.0.26100
- 未安装 VS2015、v140 或 v140_xp 工具集

此前只能做静态源码对照。本轮验证一个更快的路径：用 VS2022 `cl.exe /c` 配合 `server_win64.vcxproj` 的 Release|x64 宏与 include 路径，单独编译已回填的源文件，至少把补丁从“静态对照”推进到“真实工程头文件/宏环境下的语义编译通过”。

## 二、方法

工作脚本：`scripts\make_compile_check.py`。

1. 从 `src\game\server\server_win64.vcxproj` 的 Release|x64 `ClCompile` 节点提取：
   - `AdditionalIncludeDirectories`：23 项，其中 `$(IntDir)` 跳过、两个不存在的 `control` 目录跳过，实际解析 18 个存在目录；
   - `PreprocessorDefinitions`：去除 `%(PreprocessorDefinitions)` 并去重后为 43 个宏。
2. 生成 `work\compile_check\cs_gameinterface.rsp` 与 `cs_gamerules.rsp`（均为 ASCII），其中包含上述 `/I` 与 `/D` 列表，以及 `/nologo /c /MT /w /Zc:threadSafeInit-`。
3. 通过 `work\compile_check\run_compile.bat` 调用 VS2022 的 `vcvars64.bat`，以工作区中的**回填副本**为输入：
   - `..\src_backfill\cs_gameinterface.cpp`
   - `..\src_backfill\cs_gamerules.cpp`
4. 产物全部写到 `work\compile_check`；未使用 VS2015 快照源编写，只读取快照头文件/库目录，未修改只读快照。

未使用工程 PCH（`cbase.h` 由源码自行包含）、未链接、未运行工程预构建/后构建步骤。

## 三、结果

| 回填文件 | 源文件 | cl 退出码 | 生成对象 | 日志 |
|---|---|---|---:|---|
| V9 | `work\src_backfill\cs_gameinterface.cpp` | 0 | `work\compile_check\cs_gameinterface.obj`（328,998 字节） | 仅文件名 `cs_gameinterface.cpp` |
| V6 | `work\src_backfill\cs_gamerules.cpp` | 0 | `work\compile_check\cs_gamerules.obj`（3,264,423 字节） | 仅文件名 `cs_gamerules.cpp` |

对象内容核对（Python 原始字节扫描）：

- `cs_gamerules.obj`：`stomp_damage` = 1，`inair` = 0。
- `cs_gameinterface.obj`：`game/gamemodeflags` = 1，`sv_game_mode_flags` = 1，`Executing server command (%u bytes)` = 1，旧格式 `Executing server command:\n%s\n---\n` = 0。

这确认新增条件、命令追加和日志格式都进入了编译对象，`inair` 块从 V6 对象中消失；也说明 V6 用到的 `g_pGameTypes->GetCurrentGameType()`/`GetCurrentGameMode()`、`CS_GameType_FreeForAll`、`CS_GameMode::FreeForAll_Survival`、`DMG_FALL` 在该工程宏和头文件环境下可用，V9 的 `CFmtStr::Length()` 可用。

## 四、验证边界

- 这是**单文件编译**，不是完整 `server.dll` 构建：没有编译其他源文件、没有链接、没有运行 `vpc.exe`、没有 PCH、没有执行完整工程构建或游戏测试。
- 编译选项使用 `/w` 抑制告警、`/MT` 静态 CRT；未使用 VS2015/v140 的完整选项组合，因此 VS2015 与 VS2022 的诊断差异尚未覆盖。
- 只证明当前两处回填在 v143 下可编译；尚未证明整个 server 工程可在 v143 下编译、链接或运行。
- `2023_port` 快照和官方安装仍未修改；C1 干净重建仍未完成。

## 五、下一步

1. 在 workspace 的工作副本上尝试完整 `server_win64.vcxproj` 的 VS2022 v143 编译；重点确认 vpc 预构建事件、静态库/CRT 兼容性和链接阶段。
2. 若完整 server 构建可行，将 V6/V9 副本并入工作副本，重建并做局域网/本地服务器运行验证。
3. 用同一套单文件编译检查继续验证后续 V7/V8/V10 回填；需要 PCH 或有特殊宏的文件可改用工程 PCH。

## 六、产物

- `work\compile_check\run_compile.bat`
- `work\compile_check\cs_gameinterface.rsp`、`cs_gamerules.rsp`
- `work\compile_check\cs_gameinterface_compile.log`、`cs_gamerules_compile.log`
- `work\compile_check\cs_gameinterface.obj`、`cs_gamerules.obj`
- `scripts\make_compile_check.py`、`scripts\check_compiled_objects.py`
