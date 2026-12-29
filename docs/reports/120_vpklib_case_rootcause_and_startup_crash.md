# 120 · C9 根因：预编译 vpklib 小写化路径；filesystem 回退实验与启动间歇崩溃

- 日期：2026-12-15
- 关联：报告 118（materialsystem 重建）、报告 119（C9 发现）
- 状态：**C9 根因已确认；filesystem 层大小写回退实验失败并已完整回退，本轮无可保留的运行二进制改动。另观察到两次启动期间歇性 `0xC0000005`（记为 C10），第三次普通启动与 `excwatch` 调试运行未复现。**

## 一、C9 根因：VPK 混合大小写条目不可达

- 官方 `pak01_dir.vpk` 只有：
  - `materials/models/weapons/Olezen/m4a4/m4a4_sil.vmt` 与 `{d,exp,n}.vtf`；
  - 没有 `olezen/m4a4/m4a4.vmt`、`olezen/m4a4/5.vmt`（模型仍引用这些路径）；
  - 模型 `models/weapons/v_rif_m4a1.mdl` 请求小写 `materials/models/weapons/olezen/m4a4/...`。
- `CMaterialSystem::FindMaterial` 会把材质名转小写（`cmaterialsystem.cpp:3140`），随后 `LoadVMTFile` 用 `materials/<name>.vmt` 调 `KeyValues::LoadFromFile`（`cmaterial.cpp:3604/3616`），最终进入 filesystem。
- VPK 的查找本身不可大小写兼容：
  - `src\vpklib\packedstore.cpp`：`OpenFile()` 对非绝对路径执行 `V_strlower(tempFileName)`；`SplitFileComponents()` 再对目录、文件名、扩展名 `V_strlower`；`FindFileEntry()` 使用 `FindNamedNodeCaseSensitive` 和 `V_strcmp`。
  - 因此不仅请求路径被转小写，VPK 内部存储的 `Olezen` 大写目录也不可能被精确匹配；经该 `vpklib.lib` 的 `OpenFile` 无法打开任何含大写字符的 VPK 条目。
- 这与报告 119 的初步判断一致，但根因已从“VPK 查找大小写敏感”进一步落实到“预编译 vpklib 无条件小写化”。

## 二、filesystem 层回退实验（失败，已回退）

- 尝试在 `CBaseFileSystem::FindFileInVPKs` 和主路径 `CBaseFileSystem::FindFile` 中增加回退：
  - 精确 `OpenFile` 失败后，用公开的 `CPackedStore::GetFileList` 枚举 VPK 文件，按 `V_stricmp` 找实际路径，再 `OpenFile(actualPath)`。
  - 首次运行暴露每条未命中都重建 13 万条目列表的性能问题；随后加入按 VPK 缓存的 `std::unordered_map` 映射，地图加载时间恢复正常。
- 调试日志证明回退匹配成功但打开仍失败：
  - `[VPKCase] lookup 'materials\models\weapons\olezen\m4a4\m4a4_sil.vmt'`
  - `[VPKCase] cache files=135622 source='d:\csgo_x64test_dsh\csgo\pak01.vpk'`
  - `[VPKCase] fallback MISS ... -> 'materials/models/weapons/Olezen/m4a4/m4a4_sil.vmt'`
- 根因在于 `OpenFile` 仍会把传入的实际大小写路径再转小写，回退在 filesystem 层无法成功。`m4a4` 与 `5` 两个路径本身不存在于官方 VPK，仍需另查其用途。
- 已恢复 `basefilesystem.cpp` 原始内容（与 `basefilesystem.orig.cpp` SHA-256 一致），并把测试运行与源码输出的 `filesystem_stdio.dll` 恢复为原始
  `B05EEEA2DEFEB3915D070F1A7159D08C3608B565B16A867F6A04EFA22B6EC448`（573,952 字节）。失败补丁保留为 `work\src_backfill\filesystem_vpk_case_fallback_unsuccessful.patch`。
- 若要修复 C9，需要重编或替换 `src\lib\public\x64\vpklib.lib`（移除路径小写化/实现大小写不敏感查找），这受 AGENTS 的 `src/lib` 保护规则限制；本轮未修改该库，需用户决定是否允许例外。

## 三、启动间歇性崩溃（C10）

- 在恢复原版 filesystem 后，两次普通 `+map de_dust2` 启动都在约 22 秒时异常退出：
  - 第一次 18:40:41 启动，18:41:04 退出；第二次 18:41:28 启动，18:41:51 退出；
  - 两次退出码均为 `-1073741819` / `0xC0000005`；WER 记录 BEX64，故障模块 unknown；
  - 日志均停在 37,311 字节，最后两行为 `GameTypes: setting game type to 0.` / `GameTypes: setting game mode to 0.`，尚未进入 `No pure server whitelist`。
- 之后使用 `excwatch`（环境变量确认携带 `+map de_dust2`）运行 60s 未捕获异常；再执行第三次普通启动，40s 时仍存活，日志 41,135 字节，`Host_NewGame`=2、`de_dust2`=8、`No pure server whitelist`=1、`Engine Error`=0。
- 同期离线 Steam 桩日志有正常 GC 握手与桥接活动，但没有错误；尚不能判断崩溃是启动竞态、离线桩交互还是其他因素。该现象为间歇性，记为 **C10**，需要反复运行及崩溃 dump/栈进一步定位。
- 两次崩溃日志、`excwatch` 日志与成功日志均在 `work\x64test\filesystemcase`。

## 四、最终状态与验证

- 测试运行模块：
  - `filesystem_stdio.dll`：`B05EEEA2...`（原始）
  - `materialsystem.dll`：`791BDF0A...`（报告 118）
  - `client_panorama.dll`：`AFFDE480...`（报告 118）
  - `server.dll`：`6B510E37...`（报告 116）
- 官方 `resource/vmtcache.txt`：SHA-256 `289099478ff79d6c2999ae25443e44e676dcd3b90f785e1912cb68c5c22cc63`，未改。
- 最终冒烟（第三次启动后停止）：`Host_NewGame`=2、`de_dust2`=8、`No pure server whitelist`=1、`Engine Error`=0、无残留 `csgo_win64`/`excwatch` 进程。
- 结论：本轮没有可保留的运行二进制修复；C9 受预编译 vpklib 制约，C10 为新增待查间歇性问题。目标“23版x64全面补齐”仍未完成，保持 active。

## 五、产物

- `work\x64test\filesystemcase\`：调试/崩溃/成功日志、`exception_watch_20261215.log`、`round29_c9_rootcause.txt`
- `work\src_backfill\filesystem_vpk_case_fallback_unsuccessful.patch`
- `%TEMP%\csgo2019_work\official_pak01_list.txt`（135,623 行）
