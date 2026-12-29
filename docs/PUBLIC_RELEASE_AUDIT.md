# 公开 / 交付审计

日期：2026-12-30  
检查对象：`D:\csgo_x64` 及 `D:\csgo23_src_probe\repo_snapshot\cstrike19_src-csgo_legacy`  
本地仓库：`D:\csgo_x64`（`main`，无远程）

## 一、结论

1. **当前能直接进 Git 的只有文档、报告、校验清单和少量上游脚本/文档**，共约 0.6 MB。
2. **不能直接公开的**是 Valve 衍生源码、编译产物（DLL/EXE/PDB）、官方二进制/资源包、逆向工程数据、含泄露源码的压缩包；这些留在本机或私有存储。
3. **当前无法建“含 V1–V127 源码改动”的代码仓**：`04_工作树_fullbuild` 与 `05_工作树_x64test现役` 的 Junction 目标不存在；`repo_snapshot` 是上游基线（672.3 MB），不是本地回填后的工作树。报告里的 `work\src_backfill\*.patch` 均未随归档保留。
4. 本地归档可校验但不可入库：`manifests/binary_archive_sha256.csv` 记录了 901 个文件、2,804.9 MB 的路径、大小和 SHA-256。

## 二、可直接提交 / 公开（A 类）

| 路径 | 说明 | 规模 |
|---|---|---:|
| `README.md` | 本仓库说明、状态与边界 | 小 |
| `.gitignore` | 屏蔽大二进制、源码镜像和 Junction | 小 |
| `docs/PROGRESS.md` | 进度总账（V127 口径） | 5 KB |
| `docs/00_总索引_csgo_x64.md` | 本地归档索引 | 4 KB |
| `docs/reports/*.md` | 157 份开发报告（92–248） | 0.53 MB |
| `docs/inventory/*.md` | 5 份盘点与清理报告 | 约 50 KB |
| `docs/upstream/*` | 上游仓库公开的 README、AGENTS、X64_PORT | 约 7 KB |
| `scripts/build_server_v143.bat` | 上游公开的 v143 构建入口 | 690 B |
| `manifests/binary_archive_sha256.csv` | 二进制归档的 SHA-256 校验清单 | 约 160 KB |

说明：

- 已扫描文档中的 `C:\Users\`、`steamid`、`7656119`、`token`、`password`、`api_key` 等关键字；未发现真实凭据或第三方私密信息，`token/password` 命中均为 cvar、字段名或占位符。
- 已把 `docs/reports/92_2019_x86_symbol_reference.md` 中一处 `C:\Users\<用户名>\...` 本地用户路径脱敏为 `<local-workspace>`。
- 第一笔提交的历史中仍包含脱敏前的该路径；若公开推送，建议先 squash/rebase 或重建为单提交。

## 三、需复核授权 / 建议仅私有保存（B 类）

| 内容 | 位置 | 规模 | 风险 |
|---|---|---:|---|
| CS:GO 2019 泄露源码树与压缩包 | `07_源码_csgo2019_src/`（含 `csgo2019_src.zip`） | 705.8 MB | 含泄露源码，公开分发有 DMCA/版权风险 |
| 上游 `cstrike19_src` 基线快照 | `D:\csgo23_src_probe\repo_snapshot\...` | 672.3 MB | 同上游仓库；源码本身公开，但需确认授权与包含的构建产物 |
| SDK 2013 源码 | `08_源码_sdk2013_src/` | 291 MB | Valve SDK 许可，再分发需遵守条款 |
| Plugins-Platform-CSGO-2023 | `09_源码_csgo_pp_2023/` | 689.3 MB | 第三方插件/SDK/工具，需逐个核对许可证 |
| 2023 基线二进制 | `10_基线_csgo23_baseline/` | 35.4 MB | 官方二进制，不可再分发 |
| Ghidra 工程、逆向记录 | `11_逆向_ghidra_proj/`、`12_逆向_csgo23_bt逆向/` | 未统计 | 逆向工程数据，含官方代码分析结果 |
| 构建日志 | `01_成果库_csgo_x64_work_results/06_构建日志/` | 27.8 MB（91 份） | 可能含本机路径/环境信息，公开前需脱敏 |

## 四、不要提交到 Git / GitHub（C 类）

本地归档 01 + 02 共 **901 文件 / 2,804.9 MB**，全部为编译产物或镜像文件，已由 `.gitignore` 排除：

| 目录 | 文件数 | 大小 | 备注 |
|---|---:|---:|---|
| `01_成果库_csgo_x64_work_results/01_运行产物_bin_x64/` | 240 | 940 MB | DLL/PDB，含 Jolt 三变体 |
| `01_成果库_csgo_x64_work_results/02_游戏模块_csgo_bin_x64/` | 8 | 240.2 MB | `server`/`client_panorama`/`matchmaking` + PDB |
| `01_成果库_csgo_x64_work_results/03_程序入口_exe/` | 15 | 15.4 MB | `csgo_win64.exe`、`srcds_x64.exe` 及中间文件 |
| `01_成果库_csgo_x64_work_results/04_版本快照_v54-v127/` | 371 | 1,561 MB | 75 个版本快照 |
| `01_成果库_csgo_x64_work_results/06_构建日志/` | 91 | 27.8 MB | 可在脱敏后单独发布 |
| `02_成果_vjolt_r3/` | 8 | 19.9 MB | 7 个二进制 + 清单 |

硬限制：

- `client_panorama.pdb` 为 **111,505,408 字节（106.34 MiB）**，超过 GitHub 单文件 100 MiB 限制。
- `server.pdb` 77.9 MB；`hammer_dll.pdb` 73.5 MB；多个 PDB 超过 GitHub 50 MB 警告线。
- GitHub 公开仓库不应包含 Valve 的 DLL、EXE、PDB、VPK、官方资源；即使放私有仓库也会显著膨胀 `.git`。

## 五、归档中的关键校验信息

| 文件 | 字节 | SHA-256 |
|---|---:|---|
| `02_游戏模块_csgo_bin_x64/server.dll` | 13,199,360 | `2b7ed636ff3738836db4b79051be4521aa9c4c342b21444878e2853d1f091642` |
| `02_游戏模块_csgo_bin_x64/client_panorama.dll` | 24,862,720 | `c4504420e5d1a17af7cc425fd027c7c91ed7c3775acb392bbeb909777db7bc49` |
| `02_游戏模块_csgo_bin_x64/client_panorama.pdb` | 111,505,408 | `ba03fc55bfd0a051945734c9bf95a40f00e699041cde99dc8875fa3a9b7dc92b` |
| `03_程序入口_exe/csgo_win64.exe` | 1,247,232 | `b457051f757963bc1d2f6ebec4dc03a2f5fb2831409a77f80e08469d82e245bd` |
| `03_程序入口_exe/srcds_x64.exe` | 450,048 | `d306d50fbabf6b02d1f3d8f8c4e67e07a14cb99fbcb807e5e15da5a9a0c105e1` |

注意：归档中的 `server.dll` 为 2026-12-16 15:55 版本，SHA-256 与 10:25 的 V127 报告值（`8ebda6db...be18e`）不同；`PROGRESS.md` 已注明两者未同步。

## 六、建议的下一步

1. 先用当前文档仓推送私有/公开仓库（推送前先确认是否需要 squash 历史）。
2. 若要建源码仓：找回 `fullbuild\csgo_legacy` 工作树，或从 `repo_snapshot` 重新拉上游后按 157 份报告重建 `src_backfill` 补丁，再单独提交源码；不要把 `07_源码_csgo2019_src` 和官方二进制一并纳入。
3. 大文件单独放本地/网盘；GitHub Releases 发布前逐个确认版权，不要直接上传 Valve 二进制。