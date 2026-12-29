# 102 · V6/V9 增量重链接与 x64 srcds 冒烟

> 更新（报告 103）：随后已在可写工作副本中用 VS2022 MSBuild/v143 完成**全量 server 工程构建**（651/651 对象重编），工程产物通过 srcds 启动冒烟，stdout 与基线一致。详见 [reports/103_v143_full_server_build_and_smoke.md](103_v143_full_server_build_and_smoke.md)。

- 日期：2026-12-15
- 关联：报告 100（回填）、报告 101（单文件编译）
- 状态：**V6/V9 回填对象已增量重链接进 x64 `server.dll`，并由 `srcds_x64` 加载到 `de_dust2` 启动阶段；不是干净重建，也未触发 V6/V9 的新行为路径。**

## 一、发现：快照已有 v143 server 构建产物

`work\src_backfill` 之外的发现：

- `src\game\server\Release_csgo\x64` 有 651 个 `.obj`、`server.pch`、`server.pdb`、`vc143.pdb`。
- `Server (CSGO).lastbuildstate` 内容为：
  `PlatformToolSet=v143;VCToolsVersion=14.44.35207;TargetPlatformVersion=10.0.19041.0;Release|x64;...`
- 快照 `game\csgo\bin\x64\server.dll` 与测试运行中的 `server.dll` SHA-256 相同：
  `9f6403f02d7dd794e1adac49e93160a428572ca42074102c6e998290bcc226b4`。
- 因此，`tools\build_x64.cmd` 虽然默认 VS2015/v140，但 server 工程至少已有一份成功的 VS2022 v143 构建产物；C1 的 server 编译/链接并非完全被 v140 缺失阻断，仍需要补做干净工程重建。

## 二、增量重链接

未修改快照；读取 `Release_csgo\x64\Server (CSGO).tlog\link.command.1.tlog` 的原始链接命令，解析对象与库，将其中两个目标对象替换为报告 101 编译好的 V6/V9 对象：

- 替换：快照的 `cs_gameinterface.obj`、`cs_gamerules.obj`
- 加入：`work\compile_check\cs_gameinterface.obj`、`cs_gamerules.obj`
- 全部对象/库输入指向只读快照；输出改到 `work\x64test\server_relink`。

结果：

- `LINK_EXIT=0`；生成 `server.dll`、`server.pdb`、`server.lib`、`server.exp`。
- 仅有原命令背景下的警告：`LNK4042`（重复的 `PLAYER_PICKUP.OBJ` 被忽略）、`LNK4098`（MSVCRT 默认库冲突）；没有 fatal error。
- 候选 `server.dll`：
  - 大小 13,356,032 字节
  - SHA-256 `f61a13b56763ce0e244f407da259963f4cf3e3ce8a01453c94964e7e6beefb6c`
  - PE Machine `0x8664`；`stomp_damage` 1 次、`inair` 0 次、`sv_game_mode_flags` 1 次、`game/gamemodeflags` 1 次。
- 快照的 `server.dll` 和两份原始对象哈希/时间戳保持不变。

## 三、srcds 冒烟

1. 备份测试运行 `csgo\bin\x64\server.dll`，换入候选 DLL。
2. 启动 `srcds_x64.exe -console -game csgo -insecure -usercon +sv_lan 1 +map de_dust2`，等待 25 秒。
3. 候选进程存活至检查时，CPU 约 5.4 秒、工作集约 964 MB；stdout 有 486 行，包含：
   - `Host_NewGame on map de_dust2`
   - `Executing dedicated server config file`
   - `CHostage::Precache ... de_dust2`
   - `Created class baseline: 20 classes`
   - `Initializing Steam interfaces for offline server`
4. 进程有 `Engine Error` 窗口。枚举该 `#32770` 对话框，唯一内容为：
   `CTextConsoleWin32::GetLine: !GetNumberOfConsoleInputEvents`
   这是重定向控制台输入导致的模态提示，`Engine Error` 是窗口标题。
5. 用原始 `server.dll` 做同参数对照，产生同样的 20,602 字节/486 行 stdout；两个 stdout 文件的 SHA-256 完全相同：
   `8bb0c435a46c30a73d47bd07d2105a1d21ad4a0b03ebdfcccd1bcb01e5dd89f9`。
   因此 `DRASTIC MEMORY OVERFLOW: Fell out of small block heap!`、资源缺失告警以及上述模态对话框均是测试运行原状，不是 V6/V9 回填/重链接引入。
6. 停止进程，恢复测试运行原始 `server.dll`；恢复后 SHA-256 重新为 `9f6403...`，与备份一致。

## 四、验证边界

- 候选 DLL 的 V6/V9 对象来自报告 101 的单文件编译（`/c /MT /w /Zc:threadSafeInit-`，未用 PCH，未使用工程优化选项）；这是**集成验证用的增量链接**，不是 C1 要求的干净 server 构建，产物大小也大于原版（13.36 MB 对 13.09 MB）。
- 冒烟验证了 DLL 能加载、进入地图启动阶段、启动输出与基线完全一致；没有触发：
  - V6 的 `stomp_damage`（需要 FreeForAll/Survival 与 `DMG_FALL` 条件）；
  - V9 的 `ApplyGameSettings`（需要 lobby/GC 下发 `game/gamemodeflags`）；
  因此新增行为仍未经游戏内行为验证。
- V6 的未对齐数值型 attacker 回退仍开放；V7/V8/V10 尚未回填。
- 测试运行和官方安装未留下候选 DLL；候选产物仅存于工作区 `work\x64test\server_relink`。

## 五、下一步

1. 以这份 v143 证据为基础，在工作副本中尝试完整 MSBuild/v143 server 工程干净构建；把 V6/V9 合入正式源文件后重建，而不只替换链接对象。
2. 设计并执行 V9 `game/gamemodeflags` 与 V6 `stomp_damage` 的行为触发测试（客户端本地局、GC/lobby 或单元测试）。
3. 继续 V7/V8/V10 回填；补齐 V6 数值回退；更新候选过滤基线。

## 六、产物

- `work\x64test\server_relink\server.dll`（候选）、`server.pdb`、`server.lib`、`server.exp`
- `work\x64test\server_relink\link_server.rsp`、`link.log`、`run_link.bat`
- `work\x64test\server_relink\relink_smoke_evidence.csv`
- `work\x64test\srcds_smoke_stdout.log`（候选）、`srcds_enum_stdout.log`（原始对照）、`srcds_smoke_stderr.log`
- 报告 101 的 `work\compile_check\cs_gamerules.obj`、`cs_gameinterface.obj`
- 测试运行 `csgo\bin\x64\server.dll.bak_preV6V9relink_20261215`
