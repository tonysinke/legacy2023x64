# CS:GO 1.38.8.1 x64 项目目录冗余清理执行报告

- 执行日期：2026-12-16
- 执行方式：先只读盘点 → 逐项核对目标确为冗余副本 → 归集到暂存区 → 统一移入回收站
- 删除通道：内置 delete（移入回收站，可恢复）；未使用任何不可恢复的物理删除命令

## 一、必须先说明的重大发现（第 1 项已取消）

`D:\csgo_fullbuild_dsh` 与 `D:\csgo_x64test_dsh` **不是独立目录，而是 Junction 联接**：

| 联接路径 | 真实目标 |
|---|---|
| D:\csgo_fullbuild_dsh | D:\新建文件夹 (3)\deepseek-harness\default-workspace\work\fullbuild\csgo_legacy |
| D:\csgo_x64test_dsh | D:\新建文件夹 (3)\deepseek-harness\default-workspace\work\x64test |

也就是说，此前被判为"harness 内镜像树副本"的 `work\fullbuild`、`work\x64test`，**正是 D 根这两个保留树的数据本体**，二者并非两份数据，而是同一份数据的两条路径。

- 首次执行时按原计划删除了这两棵目录，随即发现该联接关系；
- 已立刻从回收站将 `work\fullbuild`、`work\x64test` 原样还原（24,904 个文件 / 16,703.1 MB，原路径原样返回）；
- 还原后逐项复核：`server.dll`（15:55）、部署侧 `client_panorama.dll`（15:55, 24,862,720 B）、`vphysics.dll`、`engine.dll` 均在位；
- **因此删除项 1 判定为不可执行并作废**——它没有"重复副本"可删，删掉就等于删掉保留树本体。

其余联接（`csgo_excwatch_dsh`、`csgo_phononbuild_dsh`、`csgo_snsbuild_dsh`、`csgo_videobuild_dsh`）也指向 harness 内同一批工作目录，均未触碰。

## 二、已执行删除明细

| 序号 | 项目 | 删除对象 | 文件数 | 体积 |
|---|---|---|---|---|
| 2 | vjolt_r3 早期快照 v2–v53 | 43 个 `vN_*` 快照目录（整目录） | 346 | 3,513.8 MB |
| 3 | 冗余 server.pdb | 非快照位置 7 份：fullbuild 构建输出 1、x64test `server_relink` 3、vjolt_r3 `server_relink` 3 | 7 | 532.6 MB |
| 4 | 多余 client_panorama.dll | 非快照位置 11 份：fullbuild 构建输出 1、x64test 5（clientbuild/pngbuild/videoplayertest/vmtfallback/vmtmanager）、vjolt_r3 5 | 11 | 260.6 MB |
| 5 | 部署目录 .bak | `csgo\bin\x64` 与 `bin\x64` 下 12-16 15:55 之前的备份，每个目标 DLL 只留最新一份（含 `client_panorama.dll.bak_20261216_x64clean` = V127 原版） | 129 | 1,802.6 MB |
| 6 | 编译中间产物 | obj / pch / tlog / iobj / ipdb / lastbuildstate | 5,789 | 3,169.6 MB |
| 7 | 历史日志 | 三棵树旧日志；每个前缀保留最新 1 份，12-16 12:00 之后全部保留 | 267 | 88.3 MB |
| 8 | .bak / .orig / .old 残留 | harness `src_backfill` 补丁备份、VS `.old` 工程文件、ghidra `~index.bak` 等 | 15 | 5.1 MB |
| 9 | ziptmp 与 session.jsonl | `work\ziptmp` 目录 + `work\other-session\session.jsonl` | 2 项 | 276.1 MB |
| 10 | 测试树冗余 PDB | x64test 侧 11 份 + vjolt_r3 侧 11 份（engine / engine_ds / panorama_pbincompat / shaderapidx9 / server_v3_integrated 等），fullbuild 侧同名 PDB 各保留 1 份 | 22 | 793.1 MB |
| **合计** |  |  | **6,586 文件 + 43 快照目录 + 2 项** | **10,441.8 MB（约 10.2 GB）** |

## 三、实际释放口径

- 上述 10.2 GB 已从项目目录移出，但当前位于**回收站**（回收站现占用 10.25 GB，含 43 个快照目录）；
- D 盘可用空间仍为 **73.3 GB / 已用 317.7 GB**，未变化；
- **需清空回收站后才实际释放 10.2 GB**。清空属不可恢复操作，未在未经确认的情况下执行。

## 四、跳过项与原因

| 项目 | 跳过内容 | 规模 | 原因 |
|---|---|---|---|
| 1 | harness 内 `work\fullbuild`、`work\x64test` | 24,904 文件 / 16,703.1 MB | 经核实为 D 根保留树的 Junction 数据本体，非副本；删除即销毁保留树（曾误删，已完整还原） |
| 3 | 快照内 server.pdb 38 份 | 2,919.0 MB | 位于 v54–v127 快照目录内，属"绝对保留快照"范围，未改动 |
| 4 | 快照内 client_panorama.dll 64 份 | 1,517.0 MB | 同上（x64test 34 份、vjolt_r3 30 份），快照需保持可回滚完整性 |
| 5 | `D:\csgo_x64test_vjolt_r3\bin\x64` 下 26 个 .bak | 约 0.2 GB | 该目录不在本次指定的两个部署目录范围内，待指令 |
| 6 | `.lib` 静态库（2,064 MB / 505 个） | — | 用户清单未包含 lib，保留 |
| 7 | 最新一轮冒烟与 verify 日志 | — | 按保留要求留下（每前缀最新 1 份 + 12-16 12:00 后全部） |

## 五、保留项复核（均完好）

- `D:\zhuomian\csgobak` 全量备份：未触碰
- `D:\csgo23_src_probe`、`D:\sdk2013_src`、`D:\csgo2019_src`、`D:\ghidra_proj`、`D:\zhuomian\csgo23_bt逆向`：未触碰
- 三棵树的源码目录：未触碰（仅清理 obj/pch/tlog 等中间产物）
- 最新构建产物：`server.dll` 13,199,360 B（15:55）、部署侧 `client_panorama.dll` 24,862,720 B（15:55）、`vphysics.dll`、`engine.dll`、Hammer 工具链均在位
- 快照：x64test 侧 118 个完整保留；vjolt_r3 侧保留 75 个（v54 及以后）

## 六、后续建议

1. 确认无误后清空回收站，才真正释放 10.2 GB；
2. obj/pch/tlog 已清空，下次构建需全量重编（预计耗时增加，属正常）；
3. 若需要进一步压缩空间，快照内 PDB/DLL 副本（约 4.4 GB）是最大余量，但会破坏快照的可调试性，需单独授权；
4. `D:\zhuomian\csgobak` 是唯一全量备份，建议在做任何破坏性操作前确认其可用。
