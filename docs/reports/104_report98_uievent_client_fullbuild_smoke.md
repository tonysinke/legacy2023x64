# 104 · 报告 98 与 UIEventSet 源修复集成：client_panorama v143 全量构建与实机验证

- 日期：2026-12-15
- 关联：报告 96（UIEventSet 二进制补丁待源修复）、报告 98（matchmaking 源码待并入）、报告 103（v143 构建路线）
- 状态：**报告 98 的 `UTIL_GenerateMMGameType` 源码已并入工作副本；UIEventSet 空保护已回填源文件；`panorama_client` 与 `client_panorama` 均以 VS2022/v143 全量重编成功；测试客户端主菜单与 `de_dust2` 冒烟通过，866 次 matchmaking 告警归零，UIEventSet 崩溃不再出现。**

## 一、源码改动

### 1.1 并入报告 98 的 `UTIL_GenerateMMGameType`

- 工作副本目标：`work\fullbuild\csgo_legacy\src\game\shared\cstrike15\cstrike15_matchmaking_utils.cpp`
- 用 `work\src_recon\cstrike15_matchmaking_utils.cpp`（7,836 字节）覆盖，原件保存为 `.preReport98`。
- 该文件同时被 server 和 `client_panorama` 工程的 `ClCompile` 收录。
- server 工作副本重建时第一次因源文件 mtime 早于上次对象而被 MSBuild 跳过；更新时间戳后重新编译成功（`MSBUILD_EXIT=0`），但链接后 server.dll 中该函数/字符串因 server 未引用而被 `/OPT:REF` 移除，符合链接行为。真正生效的是客户端。

### 1.2 UIEventSet 空字符串源修复

报告 96 中指出的 `UIEventSet<const char*>` 在 `pFrom==NULL` 时直接 `strdup` 的崩溃，已回填到：

`src\panorama\uievent.cpp`（工作副本中；原件 `.preUIEventNull`）：

```cpp
template <>
void UIEventSet( const char** pTo, const char *&pFrom )
{
	if ( pFrom )
	{
		*pTo = strdup( pFrom );
	}
	else
	{
		*pTo = NULL;
	}
}
```

- 暂存副本/补丁：`work\src_backfill\uievent.cpp`、`uievent.cpp.orig`、`uievent.cpp.patch`。
- `uievent.cpp` 由 `panorama_client` 与 `panorama` 工程编译，也被客户端的 `panorama_client.lib` 链接；本轮重建了 `panorama_client` 和 `client_panorama`，未重建 `panorama.dll`。

## 二、v143 构建结果

### 2.1 `panorama_client` 静态库

- MSBuild/v143 构建 `src\panorama\panorama_client_win64.vcxproj`，`MSBUILD_EXIT=0`。
- 67/67 个 `.obj` 于 2026-12-15 重编；`uievent.obj` 3,614,047 字节。
- 输出 `src\panorama\Release\x64\panorama_client.lib`：82,403,936 字节。
- 构建日志：`panorama_client_v143_build.log`（434,455 字节）。

### 2.2 `client_panorama`

- MSBuild/v143 构建 `src\game\client\client_panorama_win64.vcxproj`，`MSBUILD_EXIT=0`。
- **809/809** 个 `.obj` 于 2026-12-15 重编；`client.pch` 重建。
- 日志：8,750,025 字节、77,996 行、0 个 error；确认 `cstrike15_matchmaking_utils.cpp` 被编译。
- 输出：`client_panorama.dll` **24,840,704 字节**，SHA-256
  `e26fa69241a24cda76002152bfe8205baafda43a268e7e2fa9d2730a1f14950b`；
  `client_panorama.pdb` 111,333,376 字节。
- 新 DLL 已包含报告 98 的字符串：`Cannot queue for match on unknown mapgroup`、`mg_lobby_mapveto`、`mg_dz_ember`、`mg_ar_lunacy` 各 1 次。
- 构建使用 ASCII junction `D:\csgo_fullbuild_dsh`；VPC 预构建与部署后构建被禁用，未修改快照或官方安装。

## 三、实机验证

测试运行：`D:\csgo_x64test_dsh`。当前安装的是重建后的 `client_panorama.dll`；原二进制补丁客户端已备份为
`csgo\bin\x64\client_panorama.dll.bak_preReport98Build_20261215`。

### 3.1 主菜单（`-insecure`）

- 参数：`-condebug -insecure -novid -worldwide -d3d9ex -windowed -noborder -w 1280 -h 720`
- 启动 30 秒后进程存活、响应正常，窗口标题 `Counter-Strike: Global Offensive`；`-insecure` 触发的空字符串事件路径不再崩溃（无 `Engine Error`、无 `strdup` 相关崩溃）。
- `console.log` 关键计数：
  - `Cannot queue for match on unknown game mode`：**0**（旧日志为 **866**）
  - `Cannot queue for match on unknown mapgroup`：0
  - `Engine Error`：0；`strdup`：0
  - 既有问题仍在：`Failed to init phonon`：34,296；`Unable to localize`：14；主菜单音乐文件缺失。（归档日志 5,259,262 字节、68,749 行）
- 日志与截图已归档；截图 `client_report98_mainmenu_20261215.png`。

### 3.2 `de_dust2` 本地局

- 参数在主菜单参数基础上加 `+map de_dust2`；等待 40 秒。
- 进程存活并响应，CPU 约 74 秒、工作集约 2.4 GB；日志 5,321,883 字节、70,366 行。
- 关键计数：`Host_NewGame` 2、`de_dust2` 8、`HUD` 22、`Engine Error` 0、`strdup` 0；matchmaking 两类告警均为 **0**。
- 既有问题仍在：`Failed to init phonon` 35,142、`Unable to localize` 50。
- 截图 `client_report98_dedust2_20261215.png`。

对比旧日志 `console_prefix_report98.log`（124,545 字节）中的 866 条告警，新客户端的两轮日志均为 0，验证报告 98 的源码恢复已经真正解决该问题。

## 四、边界与遗留

- 测试运行现在使用重建客户端；原二进制补丁客户端保留备份。测试运行 `server.dll` 仍是报告 103 恢复后的原版，本次未部署工程构建 server。
- 未重建 `panorama.dll`：`code.pbin` V2 签名 bypass 仍是测试运行二进制补丁；`panorama.dll` 内的 `uievent.cpp` 也没有随本轮重建（本轮只改了 `panorama_client`/`client_panorama` 路径）。
- V6 `stomp_damage` 与 V9 `ApplyGameSettings` 新行为路径仍未触发验证；V6 数值型 attacker 回退仍未对齐。
- V7/V8/V10 尚未回填；其余 x64 模块（engine、materialsystem、panorama 等）尚未全部按 v143 重建。
- 既有 C3 音频问题与本地化/材质缺失仍在；本轮没有处理。

## 五、下一步

1. 以这轮既有的 v143 构建路线重建其余 x64 模块并完成整体客户端重建；为 `panorama.dll` 补充 pbin 签名兼容/源码修复。
2. 继续回填 V7/V8/V10，并解决 V6 数值回退。
3. 设计 V6/V9 新行为路径测试；验证工程构建 server 与重建客户端的组合运行。
4. 处理 phonon/音频与本地化等 C3–C6 遗留。

## 六、产物

- `work\x64test\clientbuild\client_panorama.dll`、`client_panorama.pdb`
- `work\x64test\clientbuild\client_panorama_v143_build.log`、`panorama_client_v143_build.log`
- `work\x64test\clientbuild\clientbuild_evidence.csv`
- `work\x64test\clientbuild\console_report98_mainmenu.log`、`console_report98_dedust2.log`、`console_prefix_report98.log`
- 截图：`work\x64test\clientbuild\client_report98_mainmenu_20261215.png`、`client_report98_dedust2_20261215.png`
- 源改动：`work\src_backfill\uievent.cpp`、`uievent.cpp.orig`、`uievent.cpp.patch`；报告 98 源文件仍在 `work\src_recon\`，并已进入 `D:\csgo_fullbuild_dsh` 工作副本。
