# 103 · V6/V9 VS2022/v143 全量 server 工程构建与 srcds 冒烟

- 日期：2026-12-15
- 关联：报告 100/101（回填、单文件编译）、报告 102（增量重链接）
- 状态：**V6/V9 已进入可写工作副本，并通过 VS2022 MSBuild/v143 完成 server 工程全量编译和链接（651/651 对象重编，`MSBUILD_EXIT=0`）；工程产物通过 srcds de_dust2 启动冒烟。**

## 一、构建准备

- 将原始快照复制到工作副本：
  `work\fullbuild\csgo_legacy`（robocopy 退出码 1，正常复制文件）。
- 在副本中覆盖两个回填文件，并保留 `.preV6V9` 原文件：
  - `src\game\shared\cstrike15\cs_gamerules.cpp`（V6）
  - `src\game\server\cstrike15\cs_gameinterface.cpp`（V9）
- 第一次 MSBuild 失败在 protobuf/vnut 自定义生成步骤：工作区路径含空格与 `(3)`，部分命令未加引号，路径被截断。随后建立 ASCII junction：
  `D:\csgo_fullbuild_dsh` → `work\fullbuild\csgo_legacy`
  并从该路径重新构建。

## 二、构建命令与结果

使用 VS2022 Build Tools 17.14.45 / MSVC 14.44.35207 / Windows SDK 10.0.19041.0：

```text
MSBuild.exe D:\csgo_fullbuild_dsh\src\game\server\server_win64.vcxproj
  /p:Configuration=Release /p:Platform=x64
  /p:PlatformToolset=v143
  /p:WindowsTargetPlatformVersion=10.0.19041.0
  /p:PreBuildEventUseInBuild=false
  /p:PostBuildEventUseInBuild=false
  /p:PreLinkEventUseInBuild=false
  /p:UseEnv=true
```

- `MSBUILD_EXIT=0`。
- 构建日志：`server_v143_build.log`，5,155,732 字节、47,895 行、0 个 error。
- 651 个 `.obj` 全部为 2026-12-15 重编；构建日志记录 652 个源文件编译条目；`server.pch` 重建。
- 日志确认 `cs_gameinterface.cpp`、`cs_gamerules.cpp` 均被重新编译。
- 仅有与既有 v143 构建相同的 warning（大量 C4819 代码页告警、链接阶段 `LNK4042` 重复 `player_pickup.obj`、`LNK4098` MSVCRT 默认库冲突）。
- 生成：
  - `server.dll`：13,124,096 字节，SHA-256
    `9e5049f6c0fada0882932d5c3ebc8ccd12bbf40d23f655a89d2c62a2b30d7e86`
  - `server.pdb`：80,547,840 字节
  - `server.lib` 14,722 字节、`server.exp` 11,619 字节
- 新 DLL 字符串核对：`stomp_damage`=1、`inair`=0、`sv_game_mode_flags`=1、`game/gamemodeflags`=1、`Executing server command (%u bytes)`=1。
- 这是**完整 MSBuild 工程编译/链接**，不是报告 102 的手工对象替换；产物比手工重链接候选（13,356,032 字节）更小，且使用工程自身 PCH/优化配置。

## 三、srcds 启动冒烟

1. 备份测试运行原 `csgo\bin\x64\server.dll`，换入工程构建的 `server.dll`。
2. 启动：
   `srcds_x64.exe -console -game csgo -insecure -usercon +sv_lan 1 +map de_dust2`
3. 25 秒后进程仍存活，CPU 约 5.36 秒、工作集约 964 MB；stdout 486 行，包含 `Host_NewGame on map de_dust2`、`Executing dedicated server config`、`Hostage::Precache`、`Created class baseline`、`SteamDatagramServer_Init succeeded` 等。
4. stdout SHA-256 为
   `8bb0c435a46c30a73d47bd07d2105a1d21ad4a0b03ebdfcccd1bcb01e5dd89f9`，
   与原始 `server.dll` 基线 stdout 完全一致。
5. 仍出现测试运行原有现象：`Engine Error` 窗口（`CTextConsoleWin32::GetLine: !GetNumberOfConsoleInputEvents`，由重定向控制台输入引起）与 `DRASTIC MEMORY OVERFLOW` 日志；这些在原始 DLL 基线上同样存在，不是本次改动引入。
6. 测试进程已停止；测试运行 `server.dll` 已恢复为原哈希
   `9f6403f02d7dd794e1adac49e93160a428572ca42074102c6e998290bcc226b4`。

## 四、验证边界

- 构建命令没有显式执行 MSBuild `Rebuild` 目标；但从日志与对象时间戳看，651 个 server 对象和 PCH 均重新编译，属于全量重编。 
- 这是 **server 工程**的 v143 路线；未通过文档中的 `tools\build_x64.cmd`/VS2015 v140 路径；VPC 预构建和部署后构建步骤被禁用。
- 尚未构建客户端、engine、materialsystem、panorama 等其余 x64 模块，也未做完整解决方案构建。
- V6/V9 新行为路径未在游戏内触发：V6 `stomp_damage` 仍需 FreeForAll/Survival + `DMG_FALL` 条件，V9 `ApplyGameSettings` 仍需 lobby/GC 下发 `game/gamemodeflags`。
- V6 的未对齐数值型 attacker 回退仍开放；V7/V8/V10 尚未回填；报告 98 的 `UTIL_GenerateMMGameType` 源码尚未并入本次构建。
- 原始快照和官方安装未修改；工作副本仅位于 `work\fullbuild\csgo_legacy`。

## 五、下一步

1. 将该 v143 构建路线用于客户端及其他跑游戏所需模块的构建与集成。
2. 设计 V9 `game/gamemodeflags` 与 V6 `stomp_damage` 的行为触发测试。
3. 继续回填 V7/V8/V10 和报告 98 的 matchmaking 源码，逐步减少与 2023 目标的剩余差异。
4. 补齐 V6 数值回退并重新构建。

## 六、产物

- 全量构建工作副本：`work\fullbuild\csgo_legacy`（通过 `D:\csgo_fullbuild_dsh` 访问）
- 构建日志（工作副本）：`D:\csgo_fullbuild_dsh\server_v143_build.log`
- 工程构建产物与日志副本：
  - `work\x64test\server_relink\projectbuild\server.dll`
  - `work\x64test\server_relink\projectbuild\server.pdb`
  - `work\x64test\server_relink\projectbuild\server_v143_build.log`
  - `work\x64test\server_relink\projectbuild_evidence.csv`
- 冒烟日志：`work\x64test\srcds_projectbuild_stdout.log`（工程产物）、`work\x64test\srcds_enum_stdout.log`（原始基线）
