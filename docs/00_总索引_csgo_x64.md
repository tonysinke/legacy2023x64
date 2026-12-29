# CSGO x64 总目录索引（2026-12-22 归集）

根目录：`D:\csgo_x64\`（以后 x64 成果、源码、文档 md 统一从这里进；实体目录已移入本目录，标 JUNCTION 的是链接、实体仍在原处，以免破坏构建脚本里的绝对路径）

| 入口 | 类型 | 实体位置 / 指向 | 内容 |
|---|---|---|---|
| `00_总索引_csgo_x64.md` | 文件 | 本文件 | 目录索引 |
| `01_成果库_csgo_x64_work_results` | 实体目录 | `D:\csgo_x64\01_成果库_csgo_x64_work_results` | 原 `D:\csgo_x64_work_results`。01 运行产物(940MB) / 02 游戏模块(240MB) / 03 程序入口(15MB) / 04 版本快照 v54–v127(1,561MB) / 05 文档报告(167 个 md) / 06 构建日志 / README_x64成果索引.md |
| `02_成果_vjolt_r3` | 实体目录 | `D:\csgo_x64\02_成果_vjolt_r3` | 原 `D:\csgo_x64test_vjolt_r3`。vjolt r3 成果 7 件（vphysics.dll、vphysics_jolt_avx2/sse2/sse42.dll、server.dll、csgo_win64.exe、srcds_x64.exe）+ `vjolt_r3_成果清单.md`，19.9MB |
| `03_文档报告md` | JUNCTION | → `01_成果库...\05_文档报告` | 全部 md 文档报告（含 `PROGRESS.md`、`reports\` 248 篇、`历史盘点报告\`） |
| `04_工作树_fullbuild` | JUNCTION | → `D:\新建文件夹 (3)\deepseek-harness\default-workspace\work\fullbuild\csgo_legacy` | 完整构建工作树（src 源码 437MB、game、PROGRESS.md、构建脚本；脚本含绝对路径，实体未动） |
| `05_工作树_x64test现役` | JUNCTION | → `D:\新建文件夹 (3)\deepseek-harness\default-workspace\work\x64test` | 现役 live 运行树（bin\x64、csgo、logs、rtools；实体未动） |
| `06_源码_csgo23_src_probe` | JUNCTION | → `D:\csgo23_src_probe` | 2023 源码镜像（被 fullbuild `_stublib` 构建脚本绝对路径引用，未移动） |
| `07_源码_csgo2019_src` | 实体目录 | `D:\csgo_x64\07_源码_csgo2019_src` | 原 `D:\csgo2019_src`（2019 源码泄漏树）+ 原 D 根 `csgo2019_src.zip`(170.5MB) |
| `08_源码_sdk2013_src` | 实体目录 | `D:\csgo_x64\08_源码_sdk2013_src` | 原 `D:\sdk2013_src`，SDK2013 源码 |
| `09_源码_csgo_pp_2023` | 实体目录 | `D:\csgo_x64\09_源码_csgo_pp_2023` | 原 `D:\csgo_pp_2023`，Plugins-Platform-CSGO-2023（MM/SM 插件源码 + sdk + tools） |
| `10_基线_csgo23_baseline` | 实体目录 | `D:\csgo_x64\10_基线_csgo23_baseline` | 原 `D:\csgo23_baseline`，32 位基线二进制与 SHA256 清单 |
| `11_逆向_ghidra_proj` | JUNCTION | → `D:\ghidra_proj` | Ghidra 逆向工程库（实体未动） |
| `12_逆向_csgo23_bt逆向` | JUNCTION | → `D:\zhuomian\csgo23_bt逆向` | 逆向记录（实体未动） |

## 相关外部位置（未纳入本目录）

- `D:\steam\steamapps\common\csgo legacy` —— CSGO Legacy 现役魔改本体
- `D:\zhuomian\csgobak` —— 游戏资源全量备份（30GB）
- `D:\csgo_fullbuild_dsh` / `D:\csgo_x64test_dsh` / `D:\csgo23_src_probe` —— 因构建脚本（fullbuild 的 11 个 .bat 引用 csgo_fullbuild_dsh、x64test 的 26 个 .py 引用 csgo_x64test_dsh、_stublib 的 18 个 .cmd 引用 csgo23_src_probe）硬编码旧路径而保留的根级入口；`D:\csgo_x64_projects` 旧入口（3 个 Junction）已删除
- `work\` 下其余目录（src_backfill、localization、vguibuild 等）仍在 `D:\新建文件夹 (3)\deepseek-harness\default-workspace\work`

## 本轮同步完成的清理（2026-12-22，不考虑回滚、只留最新）

- 删除 D 根 6 个回滚备份目录：`csgo_x64_deploy_backup_20261216_2110`(47.8MB)、`csgo_x64_deploy_backup_20261217_authorleftover`(6.4MB)、`..._libpng`(3.4MB)、`..._plugins`(0.1MB)、`csgo_x64_diag_backup_20261217_2105`(0.5MB)、`csgo_x64test_dsh_backup_P03_20261219_121523`(399.9MB)
- 删除 2 个空目录：`csgo_x64dumps`、`csgo_x64test_dsh_backup_P03_20261219_121528`
- 删除工作树内备份：`work\x64test\_bak_*` 7 个目录及 .bak 文件（40 项）、`fullbuild\csgo_legacy` 内 5 个 .bak、`csgo_pp_2023` 内 16 个 .bak（共约 280MB）
