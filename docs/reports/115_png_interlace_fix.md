# 115 · PNG 交错读取告警修复（libpng 1.5.2）

- 日期：2026-12-15
- 关联：报告 97（libpng 运行时恢复）、报告 114（主菜单/进图日志清理）
- 状态：**已修复：`pngloader.cpp` 与 `imageutils.cpp` 两处 `png_read_image` 前补充 `png_set_interlace_handling`，重建部署 `panorama.dll`、`client_panorama.dll`、`server.dll`。主菜单与 `de_dust2` 的 `PNG load error` 均由 2 条降为 0；`srcds` 冒烟基线不变。**

## 一、问题与修复

- 当前主菜单和 `de_dust2` 日志各出现 2 条：
  `PNG load error Interlace handling should be turned on when using png_read_image`
- 源码中只有两处 `png_read_image`：
  - `src\common\pngloader.cpp`（第 220 行附近）→ `panorama_win64.vcxproj`（`panorama.dll`）
  - `src\common\imageutils.cpp`（第 1001 行附近）→ `client_panorama_win64.vcxproj`、`server_win64.vcxproj`
- libpng 读取 Adam7 交错 PNG 时要求应用调用 `png_set_interlace_handling()`；原代码未调用。修复在两处 `png_read_update_info` 前各加入：
  ```c
  png_set_interlace_handling( png_ptr );
  ```
  - `pngloader.cpp` 第 197 行
  - `imageutils.cpp` 第 974 行

## 二、构建与部署

| 产物 | 大小 | SHA-256 | 旧版备份（测试运行） |
|---|---:|---|---|
| `panorama.dll` | 3,098,112 | `373756824058079ab44589d21cbaf87df2cf218335384c867967b56661107cca` | `8eae0d18...` |
| `client_panorama.dll` | 24,840,704 | `02146d591d43f002c410c399f4f0d42e6cca0a008b948c123d8749344c247ef9` | `28ff4a0a...` |
| `server.dll` | 13,125,632 | `3d33a879596bffc2f3aa6f15029213ee6b61ea3f5de25d3228076376b171843f` | `e22f1e02...` |



- 三个工程均以 VS2022/v143 增量构建成功；日志确认 `pngloader.cpp`/`imageutils.cpp` 重新编译并重新链接。`server.dll` 由此前 V3/V6/V9 源码继续构建，保留既有回填。
- 测试运行旧文件分别备份为 `*.bak_prePNGInterlace_20261215`；部署后测试运行使用上述新模块。

## 三、验证

- **主菜单 30s**：进程存活；`PNG load error` **0**（修复前 2）；`Engine Error` 0、音效/语音错误 0、`Unable to localize` 14、phonon 1；日志 12,018 字节/159 行。
- **`de_dust2` 40s**：进程存活；`PNG load error` **0**（修复前 2）；`Host_NewGame` 2、`de_dust2` 8、`Engine Error` 0、音效/语音错误 0、`Unable to localize` 36、phonon 1；日志 42,418 字节/794 行。
- **`srcds` 25s**：新 `server.dll` 配合现有引擎启动，stdout 20,602 字节/485 行，SHA-256
  `8bb0c435a46c30a73d47bd07d2105a1d21ad4a0b03ebdfcccd1bcb01e5dd89f9`，与基线一致；`Host_NewGame` 2、`PNG load error` 0。窗口仍显示既有 `Engine Error` 控制台模态；已停止，无残留进程。

## 四、本轮其他调查

- 尝试用命令行参数复现 `PROGRESS.md` 的连续换图/退出异常：
  - `+map de_dust2 +map de_inferno +quit`：进程约 8.4 秒后以 `exit code 0` 退出，日志无 `Host_NewGame`，`+quit` 在进图前生效，未出现 `too many commands`。
  - `+map de_dust2 +map de_inferno`（无 `+quit`）：保持存活，但只加载 `de_dust2`（`Host_NewGame` 2，`de_inferno` 0），未加载第二张图，也没有命令过多/断开日志。
  - 探针日志归档于 `work\x64test\mapchange_probe\`。需要真实键鼠换图、RCON `changelevel` 或配置链才能进一步复现，本轮未修复该项。

## 五、边界

- 只修复了 PNG 交错读取告警；`Unable to localize`（14/36）、`Error parsing BotProfile.db - unknown attribute 'Rank'`、`knife_skeleton.vmt` 等材质/BotProfile 告警仍在。
- 连续换图命令过多/换图后退出异常仍未定位；真实 x64 NVAPI、真实 x64 Steam Audio/phonon、本地化、VPhysics、VPK v1、V1/V2/V4/V5、V6 数值回退、V7/V8/V10 回填等仍未完成。
- 目标“23版x64全面补齐”尚未达到，保持 active。

## 六、产物

- `work\x64test\pngbuild\panorama.dll`、`client_panorama.dll`、`server.dll`
- `work\x64test\pngbuild\build_panorama.log`、`build_client_panorama.log`、`build_server.log`
- `work\x64test\pngbuild\console_mainmenu_after_pngfix_20261215.log`、`console_dedust2_after_pngfix_20261215.log`
- `work\x64test\pngbuild\srcds_pngfix_stdout.log`、`srcds_pngfix_stderr.log`
- `work\x64test\pngbuild\round23_png_fix_summary.txt`、`pngbuild_evidence.csv`
- `work\x64test\mapchange_probe\mapchange_probe_summary.txt`、`console_multimap_commandline_20261215.log`、`console_quit_commandline_20261215.log`
