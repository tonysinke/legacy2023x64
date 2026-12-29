# CS:GO Legacy 2023 x64 移植记录

本仓库存放“CS:GO 2019 源码 → x64 Legacy 2023”移植工作的进度文档、开发报告、归档索引与产物校验清单。上游源码基线为 [FJH03/cstrike19_src](https://github.com/FJH03/cstrike19_src) 的 `csgo_legacy` 分支。

## 当前状态

- 文档与归档口径：**2026-12-16，V127**（2026-12-22 完成归集，2026-12-30 建仓）。
- 已完成：x64 客户端 / 专服及 engine、materialsystem、shaderapidx9、panorama、音频链路等主模块全量构建；V1–V127 行为回填；vjolt r3 物理后端构建；157 份开发报告（92–248）。
- 关键缺口：
  - `04_工作树_fullbuild` 与 `05_工作树_x64test现役` 的 Junction 目标当前不存在，V1–V127 的源码改动与补丁未保留在可访问目录中；本仓库因此只收录文档、清单和报告，不含源码改动。
  - 大体积二进制、PDB、构建日志和第三方源码镜像留在本机 `D:\csgo_x64`，不纳入 Git。
  - 12-17～12-20 的 live 新产物只在 12-22 清理报告中有记录，归档副本仍停在 12-16。

## 仓库结构

| 路径 | 内容 |
|---|---|
| `docs/PROGRESS.md` | 项目进度总账（停在 V127） |
| `docs/00_总索引_csgo_x64.md` | `D:\csgo_x64` 本地归档总索引 |
| `docs/reports/` | 157 份编号开发报告（92–248） |
| `docs/inventory/` | 5 份目录盘点与清理报告 |
| `docs/upstream/` | 上游基线文档：README、AGENTS、X64_PORT |
| `scripts/build_server_v143.bat` | 上游 v143 服务端构建入口 |
| `manifests/binary_archive_sha256.csv` | 本地归档 901 个文件的路径、大小与 SHA-256（约 2.8 GB，不入库） |
| `docs/PUBLIC_RELEASE_AUDIT.md` | 公开/交付审计：哪些能直接交、哪些不能 |

## 本地归档（未纳入 Git）

以下目录仍在 `D:\csgo_x64`，由 `.gitignore` 排除：

- `01_成果库_csgo_x64_work_results/`：运行产物 940 MB、游戏模块 240 MB、程序入口 15 MB、版本快照 1.56 GB、文档报告 0.6 MB、构建日志 27.8 MB。
- `02_成果_vjolt_r3/`：7 个 vjolt r3 文件约 19.9 MB。
- `07_源码_csgo2019_src/`、`08_源码_sdk2013_src/`、`09_源码_csgo_pp_2023/`、`10_基线_csgo23_baseline/` 及逆向工程目录：第三方/上游源码与逆向资料，未纳入本仓库。
- `repo_snapshot`：上游基线源码快照，位于 `D:\csgo23_src_probe\repo_snapshot\cstrike19_src-csgo_legacy`。

## 提交与发布说明

- 第一笔提交为原始文档基线导入，第二笔提交完成目录梳理、脱敏（报告 92 的本地用户路径）与公开审计。
- 第一笔提交的历史中仍保留脱敏前的报告 92 路径；公开推送前建议 squash/rebase 或重建单提交。
- 当前未配置远程仓库，`git remote -v` 为空；推送前请按 `docs/PUBLIC_RELEASE_AUDIT.md` 确认公开范围。