# 97 · libpng 1.5.2 运行时恢复：修复贴图转换批量失败（BACKLOG C2）

- 日期：2026-12-15
- 环境：`work\x64test`（ASCII junction `D:\csgo_x64test_dsh`）；2023 官方 Legacy 1.38.8.1 资源只读挂载
- 依据：报告 96、`scripts\build_x64test_run.ps1`、运行目录与快照二进制对比、`work\console_libpng152_dedust2_clean_20261215.log`、实机截图
- 结论：**报告 96 的 libpng 1.5.2/1.6.43 ABI 不匹配已定位并修复**。测试运行误用了补充 ZIP 中的 libpng 1.6.43；恢复快照 `game\bin\x64` 自带的 1.5.2 后，主菜单与 `de_dust2` 的版本不匹配和 `Failed to convert image data to RGBA` 日志都为 0。整体目标仍未完成。

## 一、根因

报告 96 中，测试运行加载的 `bin\x64\libpng16-16.dll` 报告 `1.6.43`，而 `panorama.dll`、`client_panorama.dll`、`server.dll` 等模块按 `libpng-1.5.2` 编译。原先只把它当作“缺 1.5.2”，实际是**运行时发生了错误的 DLL 覆盖**：

| 来源 | 文件大小 | SHA-256（前 16 位） | 内部版本串 |
|---|---:|---|---|
| 快照 `game\bin\x64\libpng16-16.dll` | 203,776 | `2e29add50c528e6b` | `libpng version 1.5.2 - March 31, 2011` |
| 补充 ZIP `extra-pak\CSGO-2019-Libs-x64-add.zip` 的 `game/bin/x64/libpng16-16.dll` | 247,380 | `f1b0a9d6cf3b8809` | `libpng version 1.6.43` |
| 修复前测试运行 `bin\x64\libpng16-16.dll` | 247,380 | `f1b0a9d6cf3b8809` | `libpng version 1.6.43` |

- `scripts\build_x64test_run.ps1` 先复制快照 `game\bin\x64`，随后解压 ZIP 的 `game/bin/x64/*.dll` 覆盖；ZIP 覆盖时只排除 `$BUILD_OWNED`，没有排除 `libpng16-16.dll`，因此快照里匹配模块的 1.5.2 被 ZIP 的 1.6.43 换掉。
- ZIP 中确有这一项：`game/bin/x64/libpng16-16.dll`，大小 247,380，SHA-256 `f1b0a9d6...303ed23f`，内部只含 `libpng version 1.6.43`。
- 修复前测试运行中的 DLL 与快照文件完全不同，且与 ZIP 项完全一致；修复后测试运行 DLL 与快照 1.5.2 的 SHA-256 完全一致（见下节）。
- 所有导入 `libpng16-16.dll` 的测试运行模块，其导入函数都能在 1.5.2 导出表中解析（缺失数均为 0）：

| 模块 | 从 libpng16-16.dll 导入函数数 | 在 1.5.2 中缺失 |
|---|---:|---:|
| `cairo.dll` | 33 | 0 |
| `libcairo-2.dll` | 33 | 0 |
| `libfreetype-6.dll` | 23 | 0 |
| `panorama.dll` | 17 | 0 |
| `client_panorama.dll` | 19 | 0 |
| `server.dll` | 19 | 0 |

因此替换为 1.5.2 不会造成导入解析失败；修复后也没有出现反向的 `Application built with libpng-1.6.43 but running with 1.5.2` 告警。

## 二、修复与验证

- 备份测试运行的 1.6.43 为 `bin\x64\libpng16-16.dll.bak_1_6_43_20261215`（247,380 字节）。
- 将快照 `game\bin\x64\libpng16-16.dll`（203,776 字节，1.5.2）复制到测试运行 `bin\x64\libpng16-16.dll`。
- 修复后文件 SHA-256：`2e29add50c528e6b97ddf86946c9fd91992b6d8b00c58fd5efef3e86378b6c35`，与快照文件一致。
- 实机日志验证：

| 运行 | libpng 版本不匹配 | `Failed to convert image data to RGBA` | `PNG load error` | 结果 |
|---|---:|---:|---:|---|
| 主菜单（带 `-console`，libpng 1.5.2） | 0 | 0 | 1 次（`Interlace handling...`） | 进程稳定，超过 15 秒；模块列表加载 `d:\csgo_x64test_dsh\bin\x64\libpng16-16.dll` |
| `+map de_dust2`（带 `-console`，libpng 1.5.2） | 0 | 0 | 2 次（`Interlace handling...`） | 进入 `de_dust2`/`INGAME`，进程稳定 |
| `+map de_dust2`（不带 `-console`，libpng 1.5.2） | 0 | 0 | 3 次（`Interlace handling...`） | 本地 loopback、bot、标准 HUD 正常；进程稳定 |

- 干净无控制台进图的截图：`work\client_de_dust2_clean_libpng152_20261215.png`。画面中可见雷达、生命/护甲、弹药、金钱、bot 状态、热身倒计时和第一人称模型，说明 HUD 贴图和图标已正常加载；这也验证了修复后的实际画面，而不只是日志计数。
- 该次干净运行的日志已保存为 `work\console_libpng152_dedust2_clean_20261215.log`（124,545 字节，SHA-256 `7500857394b1c67f29b8e78193cc31cfab5c9f7d827356dbf25c037d1dc8a57d`）；日志中 `Map: de_dust2` 与 `LOADINGSCREEN -> INGAME` 各 1 次，版本不匹配/转换失败均为 0。
- 作为对照，带 `-console` 的一次截图 `work\client_de_dust2_libpng152_20261215.png` 记录了 `PAUSEMENU`/`MenuControls` 切换，画面中没有标准 HUD；这是测试控制台/焦点状态下的 UI 现象，不是 libpng 转换失败，已归入 BACKLOG C6。干净无控制台运行的截图与日志确认 HUD 正常。

## 三、构建脚本固定

- `scripts\build_x64test_run.ps1` 新增：

  ```powershell
  $KEEP_SNAPSHOT = @('libpng16-16.dll')
  ```

  并在 ZIP 覆盖时跳过 `$KEEP_SNAPSHOT`（与 `$BUILD_OWNED` 一起判断）；同时增加 `libpng_1_5_2`/`libpng_1_6_43` 版本串校验输出。这样后续重建测试运行不会再被 ZIP 的 1.6.43 覆盖。
- 已用 PowerShell 语法解析器验证脚本通过（`script_syntax_ok`）。
- 注意：该脚本仍只解决 libpng；重新创建测试运行后，其他已手工替换的运行时修复（自编 `video.dll`、SNS no-op stub、`phonon` stub、二进制补丁）仍需要后续 C1 纳入构建/部署流程，不能因 libpng 已修复而认为测试运行可无条件重建。
- 上游作者工程中的 `deploy_x64.ps1` 以及 ZIP 本身仍包含 1.6.43；正式基线确定后，应同步在部署脚本中保留 1.5.2，或统一改用 1.6.43 头文件重新编译所有导入 libpng 的模块。当前只改了本工作区的测试运行构造脚本，未修改快照或官方安装。

## 四、当前剩余状态

- libpng 相关 ABI 错误和批量贴图转换失败已解决；`PNG load error` 只剩与官方 x86 同类型的 `Interlace handling should be turned on when using png_read_image` 警告。
- 仍存在且与 libpng 无关的问题（详见报告 96 和 BACKLOG）：
  - `Failed to init phonon: 1` 重试刷屏；主菜单/音乐加载失败。
  - 866 次 `Cannot queue for match on unknown game mode`（matchmaking 空实现）。
  - 本地化缺失、未知 2023 cvar、`Invalid blend mode (0) using pan_dx`、缺失 VMT、`globe.svg` 等资源错误、材质 `$flags` 重复定义错误、部分 blur target 面板 ID 找不到。
  - 测试运行带开发控制台时会出现 `PAUSEMENU`/`MenuControls` 和主菜单侧栏覆盖；需在 C6 中区分测试焦点/控制台行为与真实 UI 缺陷。
  - 源码回填/干净重建、真实 Steam Audio、matchmaking 行为和 2023 资产/材质兼容尚未完成。

## 五、产物与下一步

- 新增/更新的证据：
  - `work\console_libpng152_dedust2_clean_20261215.log`
  - `work\client_de_dust2_clean_libpng152_20261215.png`
  - `work\client_de_dust2_libpng152_20261215.png`（带控制台、暂停/菜单覆盖状态）
  - 测试运行备份 `bin\x64\libpng16-16.dll.bak_1_6_43_20261215`
- 脚本：`scripts\build_x64test_run.ps1`、`scripts\check_libpng_imports_152.py`、`scripts\verify_run_libpng.py`、`scripts\check_zip_libpng.py`。
- 下一步：按 BACKLOG 推进 C1（源码回填/干净重建）、C3（phonon/音频）、C4（matchmaking）、C5（本地化/UI/材质兼容）、C6（主菜单交互/无控制台回归），并继续 2023 行为差异回填。目标保持 active。
