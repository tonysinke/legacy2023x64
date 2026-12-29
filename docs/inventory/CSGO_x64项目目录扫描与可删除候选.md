# CS:GO 1.38.8.1 x64 改造相关项目目录扫描报告

- 扫描时间：2026-12-16
- 扫描方式：只读（递归枚举 + 路径/大小比对）
- **本次未删除、未移动、未修改任何文件**
- 判定口径：重复判定基于「相对路径 + 文件大小完全相同」，未做哈希校验；未读取文件正文

---

## 一、结论摘要

1. 点名范围（不含 D:\cs2.25.7）合计约 **108.5 GB / 约 95,600 个文件**，其中真正的重复数据约 **50.9 GB**，可安全回收的构建中间产物、日志、备份残留约 **15 GB**。
2. 最大重复块有两处：
   - `deepseek-harness\work\fullbuild` 与 `D:\csgo_fullbuild_dsh` **100% 相同**（8.22 GB）；
   - `deepseek-harness\work\x64test` 与 `D:\csgo_x64test_dsh` **100% 相同**（8.09 GB）。
   - 即 deepseek-harness 的 17.39 GB 中有 **16.31 GB 是 D 盘根目录两棵工程树的副本**。
3. 第二处大重复：`csgo_x64test_vjolt_r3\csgo` 与 `csgobak\csgo\csgo` 有 **456 个文件、25.09 GB 完全重复**（VPK/BSP 游戏资源）。
4. 两个 x64 测试工程里 **118 个 v* 版本快照目录完全一致**（717 条同名同大小条目，各 4.96 GB），且 `server.pdb` 在两树内共 40 份 × 76.8 MB。
5. 转储几乎没有堆积：x64 测试两树 0 个 dump；仅 `D:\cs2.25.7` 有 31 个 `.mdmp`（67.9 MB，均为 2026-11-29 CS2 崩溃）。
6. 更新最活跃的是 2026-12-16 晚间同一批目录：`vjolt_r3`(18:10)、`fullbuild_dsh`(19:12)、`csgo23_bt逆向`(19:12)、`x64test_dsh`(19:16)、`deepseek-harness`(19:16)。

---

## 二、目录清点表

| 目录 | 体积 | 文件数 | 最后修改 | 性质判断 |
|---|---:|---:|---|---|
| D:\csgo_x64test_vjolt_r3 | 36.23 GB | 2,101 | 2026-12-16 18:10 | 当前主线测试工程；含完整游戏资源 + 118 个 v* 快照 + 绝对路径散落日志 |
| D:\新建文件夹 (3)\deepseek-harness | 17.39 GB | 26,119 | 2026-12-16 19:16 | DeepSeek 侧工作区；`work` 下为 fullbuild/x64test 镜像 + 逆向分析产物 |
| D:\zhuomian\csgobak | 27.87 GB | 3,690 | 2026-12-14 22:00 | 全量游戏备份 + 37 个按日期/主题命名的局部回滚快照 |
| D:\csgo_fullbuild_dsh | 8.22 GB | 22,857 | 2026-12-16 19:12 | 完整源码树 + 全量构建输出（obj/lib/pch/pdb/tlog 密集） |
| D:\csgo_x64test_dsh | 8.09 GB | 2,035 | 2026-12-16 19:16 | 精简测试工程（无 VPK 大包，仅 maps 6.26 GB）+ 118 个 v* 快照 |
| D:\csgo23_src_probe | 6.96 GB | 22,022 | 2026-12-14 17:44 | 源码仓库快照 + 构建产物 + 原始 zip |
| D:\sdk2013_src | 1.25 GB | 9,013 | 2026-12-10 17:40 | Source SDK 2013 参考源 |
| D:\csgo2019_src | 1.17 GB | 16,397 | 2026-12-13 19:42 | CS:GO 2019 泄漏源码基线 |
| D:\ghidra_proj | 754.90 MB | 262 | 2026-12-15 23:54 | Ghidra 逆向工程库 |
| D:\zhuomian\csgo23_bt逆向 | 600.36 MB | 780 | 2026-12-16 19:12 | 逆向工程：server_r56/r57/r58 多版本 dll + CSV/脚本 |
| D:\csgo23_baseline | 35.38 MB | 10 | 2026-12-10 17:40 | 基线小样 |
| D:\csgo_excwatch_dsh | 0.21 MB | 3 | 2026-12-15 14:32 | 异常监视脚本目录 |
| D:\csgo_videobuild_dsh | 0.19 MB | 5 | 2026-12-15 14:26 | 视频/编解码试验脚本 |
| D:\csgo_snsbuild_dsh | 0.13 MB | 5 | 2026-12-15 14:38 | SNS 试验脚本 |
| D:\csgo_phononbuild_dsh | 0.11 MB | 5 | 2026-12-15 14:42 | Phonon 音频试验脚本 |
| D:\csgodemocache | 0 B | 0 | — | 空目录 |
| （边界）D:\cs2.25.7 | 58.49 GB | 4,693 | 2026-12-14 14:27 | CS2 25.7 工程，非 CS:GO 1.38.8.1，仅作参照 |

点名范围合计：**约 108.5 GB / 约 95,600 文件**。

---

## 三、重复情况（路径 + 大小判定）

| # | 重复对象 | 重复规模 | 说明 |
|---|---|---:|---|
| 1 | `deepseek-harness\work\fullbuild\csgo_legacy` ↔ `D:\csgo_fullbuild_dsh` | 22,857 文件 / 8.22 GB | 两棵树同名同大小文件 100% 对齐（D 根为该树的平铺导出） |
| 2 | `deepseek-harness\work\x64test` ↔ `D:\csgo_x64test_dsh` | 2,035 文件 / 8.09 GB | 完全一致，无任何差异文件 |
| 3 | `csgo_x64test_vjolt_r3\csgo` ↔ `csgobak\csgo\csgo` | 456 文件 / 25.09 GB | 完全相同资源（VPK 27.2 GB 主体 + BSP）；vjolt 侧独有 3.99 GB，备份侧独有 1.37 GB |
| 4 | x64 测试两树的 118 个 `v*` 快照 | 717 条目 × 2 = 各 4.96 GB | 目录名、文件名、大小三者完全交集，即同一批快照存了两份 |
| 5 | `vjolt_r3` 内 `server.pdb` | 40 份 × 76.8 MB ≈ 2.93 GB 冗余 | 每个 v* 快照各留一份同版 PDB |
| 6 | `vjolt_r3` 内 `client_panorama.dll` | 23 份 × 23.7 MB，冗余 ≈ 0.52 GB | 同名同大小多副本 |
| 7 | `csgobak` 内 `client_dll_xray_*` 系列 | 6 份 × 15.62 MB ≈ 94 MB | v3/v4/v5/v6/patch/slot12 为同一天连续试验 |
| 8 | 源码树同源 | `csgo23_src_probe\repo_snapshot` 与 `fullbuild_dsh\src` 有 15,666 个同名同大小文件（1.80 GB） | 属同一仓库不同构建态；`csgo2019_src`、`sdk2013_src` 为更早基线，非逐字重复 |

---

## 四、旧版本残留 / 构建中间产物 / 日志与转储 / 备份残留

### 4.1 旧版本残留（v* 快照序列）
- `csgo_x64test_dsh` 与 `csgo_x64test_vjolt_r3` 各有 **118 个 v* 目录**，编号 v2–v127，命名即特性批次：
  - 早期序列：v2_precache、v7_cash、v10_*、v12_v13_precache、v14_v18_burning、v19_dob、v21_dz_door … v53_squad_wipe_payout
  - v4/v8 特性线：v63–v127（exojump、tablet_dronepilot、parachute、matchstats_totals、respawn_queue、playerradio、shader 相关等）
- 单目录 3–17 个文件，平均 43 MB；含 patch、evidence txt、build.log、server.pdb/dll、panorama.dll。
- 结论：这是"逐版本快照留证"习惯产物，**仅最新若干版有保留价值**，历史版可归档或删除。

### 4.2 构建中间产物
| 目录 | 产物文件数 | 体积 | 主要构成 |
|---|---:|---:|---|
| D:\csgo_fullbuild_dsh | 6,429 | 7.27 GB | .pdb 2.17 GB / .lib 2.02 GB / .obj 1.49 GB / .pch 1.46 GB / .tlog 126 MB |
| deepseek-harness（含 work 镜像） | 6,509 | 10.90 GB | 同上，且与 fullbuild_dsh 重复 |
| D:\csgo23_src_probe | 5,772 | 5.99 GB | .lib 1.93 GB / .pdb 1.72 GB / .obj 1.36 GB / .pch 0.86 GB |
| D:\csgo_x64test_dsh | 59 | 3.46 GB | 几乎全为 .pdb（52 个） |
| D:\csgo_x64test_vjolt_r3 | 59 | 3.46 GB | 同上（与 dsh 重复） |
| D:\csgo2019_src | 1,691 | 643 MB | obj/lib/pch |
| D:\sdk2013_src | 1,402 | 782 MB | obj/lib/pch |

### 4.3 日志
| 目录 | 日志数 | 体积 | 备注 |
|---|---:|---:|---|
| D:\csgo_x64test_dsh | 582 | 152.1 MB | 与 vjolt_r3 重复 |
| D:\csgo_x64test_vjolt_r3 | 582 | 152.1 MB | 根目录另有 40+ 个 srcds_*/smoke_* 散落日志 |
| deepseek-harness | 776 | 194.7 MB | 含 124.7 MB `other-session\session.jsonl` |
| D:\zhuomian\csgobak | 88 | 140.6 MB | SourceMod 日志 L2026 10/11 月，单文件最大 16 MB |
| D:\csgo_fullbuild_dsh | 139 | 41.7 MB | |
| D:\csgo23_src_probe | 116 | 34.6 MB | |

### 4.4 转储
| 目录 | 数量 | 体积 | 时间 |
|---|---:|---:|---|
| D:\cs2.25.7 | 31 个 .mdmp | 67.9 MB | 全部 2026-11-29（access violation 批量） |
| D:\csgo_fullbuild_dsh | 6 | 0.5 MB | |
| D:\csgo23_src_probe | 6 | 0.5 MB | |
| deepseek-harness | 6 | 0.5 MB | |
| x64 测试两树 / csgobak / csgo23_bt逆向 | 0 | 0 | 未见堆积 |

### 4.5 备份与 .bak 残留
| 目录 | .bak/.orig/.before 文件 | 体积 | 备注 |
|---|---:|---:|---|
| D:\csgo_x64test_dsh | 147 | 1.82 GB | 最大单类残留（.bak_prepnginterlace 等） |
| deepseek-harness | 350 | 1.89 GB | 含 `src_backfill\*.origVxx` 共 358 个文件 |
| D:\csgo_x64test_vjolt_r3 | 27 | 50.4 MB | |
| D:\zhuomian\csgo23_bt逆向 | 20 | 7.4 MB | |
| D:\csgo_fullbuild_dsh | 6 | 3.0 MB | |

`csgobak` 内另有 **37 个**按日期+主题命名的局部回滚目录，绝大多数不足 1 MB（c4timer_*、botstuff_*、musickit_*、loadouts_* 等），体积集中在：`bsp_entities_backup_20261209` 957 MB、`r8_drawweight_20261212` 160 MB、`bin_orig_20261213` 27 MB、6 份 `client_dll_xray_*` 94 MB。

---

## 五、可删除候选清单

> 预计可回收 **约 50–53 GB**。分级依据：P0 为纯重复副本，删除后无信息损失；P1 需用户确认归属；P2 为可重建产物/日志；P3 为边界项目。

### P0 — 纯重复副本（删除不影响任何一路进度，需指定保留哪一份）

| 序 | 候选路径 | 可回收 | 理由 |
|---|---|---:|---|
| 0-1 | `D:\新建文件夹 (3)\deepseek-harness\default-workspace\work\fullbuild` 或 `D:\csgo_fullbuild_dsh`（二选一） | 8.22 GB | 两处 22,857 文件完全一致 |
| 0-2 | `deepseek-harness\default-workspace\work\x64test` 或 `D:\csgo_x64test_dsh`（二选一） | 8.09 GB | 两处 2,035 文件完全一致 |
| 0-3 | `D:\zhuomian\csgobak\csgo\csgo` 中与 `vjolt_r3\csgo` 重叠的 456 个文件 | 25.09 GB | 同路径同大小完全重复；若确认 csgobak 整体不再需要，可整目录处理 |

> 倾向建议：`deepseek-harness\work` 下是 DeepSeek 正在写入的工作区（19:16 仍在更新），D 盘根目录两棵为平铺导出/副本，**优先保留 harness，删除 D 根两份**；`csgobak` 是唯一备份，是否删除须明确授权。

### P1 — 同源副本与旧版本快照（建议确认后清理）

| 序 | 候选路径 | 可回收 | 理由 |
|---|---|---:|---|
| 1-1 | 两树中任一侧的 118 个 `v*` 快照目录（`v2`–`v53` 早期序列优先） | 约 4.96 GB / 侧 | 两侧完全一致，早期版本已被后续替换 |
| 1-2 | `vjolt_r3` 各 v* 快照内冗余 `server.pdb`（保留最新 3–5 份） | 约 2.93 GB | 40 份 76.8 MB 同版 PDB |
| 1-3 | `vjolt_r3` 内多余 `client_panorama.dll`（23 份同大小） | 约 0.52 GB | 同名同大小多副本 |
| 1-4 | `csgobak` 内 `client_dll_xray_*` 6 份保留 1–2 份 | 约 0.08 GB | 同日连续试验 |
| 1-5 | `deepseek-harness\work\ziptmp`（151.4 MB 打包残留）、`other-session\session.jsonl`（124.7 MB） | 0.27 GB | 临时打包与会话转储 |
| 1-6 | `D:\csgo23_baseline`（35.4 MB，10 文件） | 0.03 GB | 12-10 基线小样，若已被 repo_snapshot 覆盖可删 |

### P2 — 可重建产物、日志、备份残留（低风险）

| 序 | 候选路径 | 可回收 | 理由 |
|---|---|---:|---|
| 2-1 | 各树 `.obj/.pch/.tlog/.ilk`（保留 `.lib/.pdb` 视调试需要） | 约 4–5 GB | 增量编译中间物，可重建 |
| 2-2 | x64 测试两树 `.pdb`（52 个 / 3.46 GB × 2） | 约 3.46 GB / 侧 | 若不再做符号级调试可删 |
| 2-3 | 全部 `.log`（x64 测试两树 304 MB、harness 194.7 MB、csgobak 140.6 MB、其余 76 MB） | 约 0.71 GB | 历史运行日志 |
| 2-4 | `.bak/.orig/.before` 残留（x64test_dsh 1.82 GB、harness 1.89 GB） | 约 3.7 GB | 已被后续版本取代 |
| 2-5 | `csgobak` 内 30+ 个小体积日期备份目录（c4timer_*/botstuff_*/musickit_* 等） | 约 0.02 GB | 单目录 <1 MB，已被正式版本覆盖 |

### P3 — 边界项目（不属于 CS:GO 1.38.8.1 改造，如确认不再需要）

| 序 | 候选路径 | 可回收 | 理由 |
|---|---|---:|---|
| 3-1 | `D:\cs2.25.7` 的 31 个 `.mdmp` | 67.9 MB | 2026-11-29 CS2 崩溃转储 |
| 3-2 | `D:\cs2.25.7` 的 2 个 `.dem` 录像 | 1.02 GB | 2025-06-11 旧录像 |
| 3-3 | `D:\cs2.25.7\_mm_test`(61.6 MB)、`\_emu_backup`(40 MB)、5 个 `_backup_*`(3.6 MB) | 0.1 GB | 试验与旧回滚 |
| 3-4 | 空目录：`D:\csgodemocache`、`csgo23_bt逆向\dumps`、`csgobak\panorama_killcard_20261216_011117` | 0 B | 0 文件 |

### 不建议删除
- `D:\csgo_x64test_vjolt_r3`、`D:\csgo_x64test_dsh` 任一整体：均含当前构建产物与运行配置，且路径散落着 exe/dat/token 等运行态文件。
- `D:\csgo_fullbuild_dsh`（若选择保留 D 根而非 harness 镜像）。
- `D:\csgo23_src_probe\repo_snapshot`：源码仓库快照，是进度基座。
- `D:\zhuomian\csgo23_bt逆向\backup`（314.6 MB）：逆向工程回滚点。
- `D:\ghidra_proj`（754.9 MB）：逆向工程库，重建成本高。
- `D:\csgo2019_src`、`D:\sdk2013_src`：历史基线，体积小且不可再生。
- `csgobak\csgo`（若 csgobak 是唯一游戏备份，必须先确认 vjolt_r3\csgo 完整可用）。

---

## 六、项目进度观察（供全局判断参考）

- **主线在 vjolt_r3**：37.1 GB、10 类构建子目录（enginebuild、enginedsbuild、panoramabuild、pngbuild、shaderapibuild、stdshaderblend、vmtmanager、vmtfallback、videoplayertest、_vpk_probe）+ `csgo_win64.exe` / `srcds_x64.exe` / `csgo_win64.dat`，配合 `vphysics_jolt` 物理替换，说明 x64 客户端与服务端已能启动（存在 srcds_selftest/smoke 系列日志与 `_vpk_probe`）。
- **快照编号密度**（v2–v127）显示迭代以"小特性一批一快照"推进，v63 之后的 v4/v8 线集中在 exojump、parachute、tablet_dronepilot、matchstats、respawn、playerradio、chatwheel、ping 等玩法/统计项。
- **Marvis 侧**（`D:\zhuomian\csgo23_bt逆向`）在做 server dll 的多版本逆向对照（r56/r57/r58 的 `_h` 与 `_noref_h` 双版本），并留 `backup`、`patch_backup_20261214`、`62_out` 输出。
- **DeepSeek 侧**（`deepseek-harness`）已把 fullbuild 与 x64test 全量镜像进工作区，并产出大量反编译/函数对照产物（server19/server23 functions.csv、callerprop/callprop 匹配、features19/23.pkl、Ghidra 工程副本），说明两条线在做同一套函数的对照标注。
- **时间线**：sdk2013_src / csgo2019_src / csgo23_baseline 为 12-10 前的准备期；12-13～12-15 为密集改造期；12-16 为当前活跃期（4 个目录同一晚间更新）。

---

## 七、方法与限制

- 体积、文件数、时间均来自实际递归枚举，非估算。
- 重复判定用「相对路径 + 文件大小」比对，未计算哈希；同名同大小但内容不同的概率极低，但正式删除前如需严谨可对候选再做哈希抽样。
- 未打开任何源文件正文，仅依据目录名、文件名、扩展名分布判断用途。
- 本报告仅列候选，**未执行任何删除**；后续删除需逐项授权。
