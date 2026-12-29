---
AIGC:
    Label: "1"
    ContentProducer: 001191440300708461136T1XGW3
    ProduceID: 236021e9d3b6d35e9035f1c23f28aea0_9dfc0cb8f94e11f1b0e9525400dc9a98
    ReservedCode1: 3XyIo2L+J5LZmwDjKThcAPNmx2nlCbcrcgwBPBNAxvNFUrEmx92WIWc8puF1lFylELWi99Mjkn12TyoqVkmRazCr/ATePOv2OLPBOno6EUqm/WaoEVqrzOQdX7GeXRKil4i/bhyaVRMtZaweKIo7qG/f9uGwfnCTevTdUst7o6Nxk5e9m8YQ9BX5/7I=
    ContentPropagator: 001191440300708461136T1XGW3
    PropagateID: 236021e9d3b6d35e9035f1c23f28aea0_9dfc0cb8f94e11f1b0e9525400dc9a98
    ReservedCode2: 3XyIo2L+J5LZmwDjKThcAPNmx2nlCbcrcgwBPBNAxvNFUrEmx92WIWc8puF1lFylELWi99Mjkn12TyoqVkmRazCr/ATePOv2OLPBOno6EUqm/WaoEVqrzOQdX7GeXRKil4i/bhyaVRMtZaweKIo7qG/f9uGwfnCTevTdUst7o6Nxk5e9m8YQ9BX5/7I=
---

# CS:GO x64 相关项目全盘只读盘点清单

- 盘点时间：2026-12-16
- 盘点方式：只读扫描（`os.walk` / PowerShell `Get-ChildItem` / `os.lstat`），**全程未移动、未删除、未修改任何文件**
- 体积与文件数口径：仅统计实体文件，跳过 Junction / 符号链接自身，避免重复计算
- 数据来源：目录扫描结果、`PROGRESS.md`、`reports/` 编号报告、关键产物 `lstat` 时间戳与大小

---

## 一、结论摘要

1. `D:\新建文件夹 (3)\deepseek-harness` 是本次唯一"宿主"：总量 **68,422.7 MB / 76,194 文件**，顶层只有 `default-workspace` 一个目录。
2. harness 内部**不存在任何目录级 Junction / 符号链接**；只有 `work\x64test\csgo\` 下有 **364 个文件级符号链接**（VPK 资源指向 `D:\steam\steamapps\common\csgo legacy\csgo\`）。
3. 真正的 **x64 移植工程有且只有 2 棵**：
   - `work\fullbuild\csgo_legacy`（源码 + 构建 + 部署，**5,162.0 MB / 17,055 文件**）
   - `work\x64test`（运行验证树，**14,197.5 MB / 4,262 文件**）
4. D 根 6 个 `*_dsh` 目录全部是 **Junction**，指向 harness 内的同名 `work` 子目录，**不是独立副本**；误把它们当副本删除会直接删掉 harness 内的实体树（本轮已核实指向）。
5. 全盘另有 **1 棵独立的实体 x64 试验树**：`D:\csgo_x64test_vjolt_r3`（**32,789.5 MB / 1,531 文件**），但它**缺部署位**，无法直接启动客户端。
6. **最可用、产物最新的工程是 `work\fullbuild\csgo_legacy`**：`server.dll` 15:55:03、`client_panorama.dll` 15:55:04、`csgo_win64.exe` 13:19:48、`srcds_x64.exe` 13:18:29、Jolt 三变体 16:50:56–16:51:51（全场最新）。
7. 所有产物**均无 PE 版本资源**（FileVersion / ProductVersion 为空），版本只能以时间戳、文件大小、构建日志与 `PROGRESS.md` 轮次号（V127 / v143 日志）判断。

---

## 二、deepseek-harness 结构总览

```
D:\新建文件夹 (3)\deepseek-harness\            [实体, 68,422.7 MB / 76,194 文件]
└─ default-workspace\                          [实体]
   ├─ work\                                    ← 工程主体
   ├─ links\                                   [实体, 48,234.2 MB / 53,715 文件] 外部源码/安装镜像
   ├─ reports\                                 [157 个编号报告 0–157，md]
   ├─ scripts\                                 [307 项，构建/补丁/分析脚本]
   ├─ ghidra_appdata\                          [0.4 MB / 37 文件]
   ├─ BACKLOG.md、README.md、v5_helpers_decomp.log/.txt、dob_test.obj、excwatch.obj
```

### 2.1 `work\` 各子项（体积 / 文件数 / 性质）

| 子项 | 体积 | 文件数 | 性质 |
|---|---:|---:|---|
| `fullbuild` | 5,162.0 MB | 17,055 | 完整 x64 移植源码/构建工程（实体） |
| `x64test` | 14,197.5 MB | 4,262 | x64 运行验证树（实体） |
| `ghidra_proj_local` | 442.1 MB | 18 | Ghidra 逆向工程库（csgo23.gpr/.rep） |
| `src_backfill` | 63.4 MB | 350 | 源码回填补丁 `.origV*` |
| `vguibuild` | 15.5 MB | 9 | vguimatsurface 单独构建产物 |
| `localization` | 15.3 MB | 4 | 本地化 |
| `compile_check` | 3.4 MB | 7 | 编译检查 obj/rsp |
| `src_recon` | 0.5 MB | 18 | 源码重构草稿 |
| `other-session` | 0.5 MB | 4 | 会话残留 |
| `excwatch` / `phononbuild` / `snsbuild` / `videobuild` / `pbin_inspect` / `pdbtool` / `vaudio_miles_build` / `ghidra_appdata` | 0.1–0.2 MB 各 | 1–5 各 | 单点试验/工具（`_dsh` Junction 指向目标） |
| `vpk_code` | 0.0 MB | 0 | 空目录 |
| `x64test_automm_backup` | 0.0 MB | 2 | 配置备份 |

### 2.2 `links\` 各子项（外部源码/安装镜像，非工程本体）

| 子项 | 体积 | 文件数 | 内容 |
|---|---:|---:|---|
| `legacy_install` | 37,391.5 MB | 5,232 | CS:GO legacy 原版安装（32 位游戏本体，x64test 的 VPK 链接来源最终指向 Steam） |
| `2023_port` | 6,980.8 MB | 22,021 | CS:GO 2023 泄漏源码（与 `D:\csgo23_src_probe` 近乎全等） |
| `sdk2013` | 1,277.4 MB | 9,013 | Source SDK 2013（与 `D:\sdk2013_src` 同规模） |
| `2019_src` | 1,193.9 MB | 16,397 | CS:GO 2019 泄漏源码（与 `D:\csgo2019_src` 同规模） |
| `ghidra_proj` | 754.9 MB | 262 | Ghidra 项目（与 `D:\ghidra_proj` 同规模） |
| `2023_reverse` | 600.4 MB | 780 | 逆向取证数据（与 `D:\zhuomian\csgo23_bt逆向` 同规模） |
| `2023_baseline` | 35.4 MB | 10 | 32 位基线二进制（与 `D:\csgo23_baseline` 同规模） |

---

## 三、x64 移植工程逐项清单

### 3.1 `work\fullbuild\csgo_legacy` —— 主工程（**推荐使用**）

| 项目 | 值 |
|---|---|
| 路径 | `D:\新建文件夹 (3)\deepseek-harness\default-workspace\work\fullbuild\csgo_legacy` |
| 类型 | **实体目录**（非链接） |
| 体积 / 文件数 | 5,162.0 MB / 17,055（父目录 `fullbuild` 含构建日志后同体积） |
| 内容 | `src`、`game`、`tools`、`_stublib`、`_vaudio_build`、`extra-pak`、`AGENTS.md`、`PROGRESS.md`、`X64_PORT.md`、`build_*.bat`、`_b*_win64.log` |
| 可运行 EXE | ✅ `game\csgo_win64.exe` 1,247,232 B @ 2026-12-16 13:19:48<br>✅ `game\srcds_x64.exe` 450,048 B @ 2026-12-16 13:18:29 |
| 游戏 DLL | ✅ `game\csgo\bin\x64\server.dll` 13,199,360 B @ 2026-12-16 15:55:03<br>✅ `game\csgo\bin\x64\client_panorama.dll` 24,862,720 B @ 2026-12-16 15:55:04<br>✅ `matchmaking.dll` 807,424 B @ 15:55:13、`matchmaking_ds.dll` 555,520 B @ 15:55:09 |
| 引擎 DLL | `game\bin\x64` 全套：`engine.dll` 7,546,368 B @ 16:04:09、`engine_ds.dll` 7,546,368 B @ 16:04:08、`materialsystem.dll` 1,171,456 B @ 16:27:14、`tier0.dll` 17,232,384 B @ 15:55:22、`shaderapidx9.dll` 862,208 B @ 15:55:11、`panorama.dll` 3,100,672 B @ 15:55:24、`hammer_dll.dll` 11,356,672 B @ 15:55:09 |
| 物理后端 | `vphysics.dll` 171,008 B @ 15:55:51（wrapper）+ Jolt 三变体：`vphysics_jolt_avx2.dll` 1,890,304 B @ 16:50:56、`sse2` 2,008,064 B @ 16:51:43、`sse42` 1,910,272 B @ 16:51:51 |
| 状态佐证 | `PROGRESS.md`：x64 主线全部编译通过（`server_v143_build.log`、`client_panorama_v143_build.log` errors=0）；12-16 12:04 部署 + `srcds_x64.exe -game csgo +map de_dust2 -insecure` 冒烟通过；`reports\` 内含 157 份分轮报告 |
| 可用性 | **可运行**（客户端 + 专服产物齐全、时间戳最新、有冒烟实证） |

### 3.2 `work\x64test` —— 运行验证树（**可用于验证，产物次新**）

| 项目 | 值 |
|---|---|
| 路径 | `D:\新建文件夹 (3)\deepseek-harness\default-workspace\work\x64test` |
| 类型 | **实体目录**；其 `csgo\` 下有 **364 个文件级符号链接**（`pak01_*.vpk` 等 → `\\?\D:\steam\steamapps\common\csgo legacy\csgo\`） |
| 体积 / 文件数 | 14,197.5 MB / 4,262（不含链接目标） |
| 结构 | 118 个 `v*` 版本验证快照（v2 → v127）+ 29 个构建/试验子目录（`serverbuild`、`clientbuild`、`enginebuild`、`enginedsbuild`、`panoramabuild`、`pngbuild`、`server_relink`、`c7_dedicated`、`c10_workerref`、`voicecodec*`、`mapchange_probe*` 等） |
| 可运行 EXE | ✅ `csgo_win64.exe` 1,247,232 B @ 2026-12-16 13:19:48<br>✅ `srcds_x64.exe` 433,152 B @ 2026-12-14 07:15:41（**旧于** fullbuild 的 450,048 B） |
| 部署 DLL | `csgo\bin\x64\server.dll` 13,199,872 B @ 2026-12-16 10:25:34（V127，**比 fullbuild 旧 5.5 小时**）、`client_panorama.dll` 24,862,720 B @ 15:55:04、`matchmaking*.dll` 15:55:09/13，另有 `.bak_20261216_x64clean` 备份 |
| 引擎 DLL | `bin\x64` 123 个文件，Jolt 三变体 16:50:56 / 16:51:43 / 16:51:51（与 fullbuild 同） |
| 可用性 | **可运行**；但 `server.dll` 与 `srcds_x64.exe` 未同步到 fullbuild 最新版，属"历史快照+可跑基线" |

### 3.3 `D:\csgo_x64test_vjolt_r3` —— 独立实体试验树（**不完整，不可直接启动客户端**）

| 项目 | 值 |
|---|---|
| 路径 | `D:\csgo_x64test_vjolt_r3` |
| 类型 | **实体目录**（非 Junction）；`csgo\` 内 VPK 为**实体文件**（`pak01_000.vpk` 137,371,726 B、`pak01_dir.vpk` 17,914,019 B），无符号链接 |
| 体积 / 文件数 | 32,789.5 MB / 1,531（其中 `csgo\` 资源 29,785.5 MB / 661 文件） |
| 结构 | 75 个 `v*` 快照（v2 起，少于 x64test 的 118）+ 与 x64test 同构的 29 个试验子目录 |
| 可运行 EXE | ✅ `csgo_win64.exe` 1,247,232 B @ 13:19:48；✅ `srcds_x64.exe` 433,152 B @ 12-14 07:15:41；`csgo_win64.dat` 4 B @ 16:27:07（占位） |
| 引擎 DLL | `bin\x64` 全套（`engine.dll`、`engine_ds.dll`、`materialsystem.dll` 16:27:14、`tier0.dll` 等）；Jolt 三变体 **16:27:38–16:27:41（全场最旧一批）** |
| **关键缺口** | `csgo\bin\x64\` **为空目录** → 无 `client_panorama.dll`、无 `server.dll`、无 `matchmaking*.dll`；全树（排除快照）仅试验构建残留：`pngbuild\server.dll` 13,125,632 B @ 12-15 17:48、`botprofilebuild\server.dll` 13,125,632 B @ 17:57、`server_relink\server.dll` 13,356,032 B @ 15:33 |
| 可用性 | **不可直接运行客户端**；有 `r3_smoke7.log`（17:59，含 `Game.dll loaded`、`Server is hibernating`）证明专服曾短时起来，但多次瞬退且无正常 shutdown |

### 3.4 D 根 `*_dsh` 入口（全部为 Junction，非副本）

| 入口 | 类型 | 实际指向 | 目标体积/文件数 | 含可运行产物 |
|---|---|---|---:|---|
| `D:\csgo_fullbuild_dsh` | Junction | `...\work\fullbuild\csgo_legacy` | 5,162.0 MB / 17,055 | ✅ 同 3.1 |
| `D:\csgo_x64test_dsh` | Junction | `...\work\x64test` | 14,197.5 MB / 4,262 | ✅ 同 3.2 |
| `D:\csgo_excwatch_dsh` | Junction | `...\work\excwatch` | 0.2 MB / 3 | ❌ |
| `D:\csgo_phononbuild_dsh` | Junction | `...\work\phononbuild` | 0.1 MB / 5 | ❌ |
| `D:\csgo_snsbuild_dsh` | Junction | `...\work\snsbuild` | 0.1 MB / 5 | ❌ |
| `D:\csgo_videobuild_dsh` | Junction | `...\work\videobuild` | 0.2 MB / 5 | ❌ |

> 结论：`_dsh` 只是 harness 的"桌面快捷方式"，**D 盘并没有独立的 fullbuild / x64test 副本**。删除 Junction 指向的实体树会造成 harness 内工程丢失。

---

## 四、全盘其他 x64 / CS 相关目录（名称含 x64、vjolt、_dsh、csgo、cs2）

| 路径 | 类型 | 体积 | 文件数 | 内容与 x64 判定 |
|---|---|---:|---:|---|
| `D:\csgo_x64test_vjolt_r3` | 实体 | 32,789.5 MB | 1,531 | 见 3.3（x64 试验树，缺部署位） |
| `D:\csgo23_src_probe` | 实体 | 7,130.8 MB | 22,022 | `repo_snapshot\cstrike19_src-csgo_legacy` + `cstrike19_src.zip`；源码镜像，**无 x64 产物**；与 `harness\links\2023_port`（6,980.8 MB / 22,021）近乎全等 |
| `D:\csgo2019_src` | 实体 | 1,193.9 MB | 16,397 | `csgo-2019-source-leak-main`、`game`、`_lfs_ptr_backup`、`_bak_x64port`（仅 `memstd.cpp.bak2` 1 个文件，**不是工程**）；源码备份，**无 x64 产物** |
| `D:\csgo23_baseline` | 实体 | 35.4 MB | 10 | `orig_bin` 下 `csgo.exe`、`bin\{engine,materialsystem,tier0,vstdlib,steam_api}.dll`、`inf`、`SHA256SUMS.txt`；**32 位基线二进制**，非 x64 |
| `D:\zhuomian\csgobak` | 实体 | 28,540.9 MB | 3,690 | legacy 插件/配置备份树；含 43 个 x64 exe/dll，但为 **SourceMod 扩展**（`sdktools.ext.2.css.dll`、`sdkhooks.ext.2.css.dll`、`game.cstrike.ext.2.css.dll` 等，2026-09-02 21:58–21:59），属插件生态，**不是引擎 x64 移植工程** |
| `D:\zhuomian\csgo23_bt逆向` | 实体 | 600.4 MB | 780 | 逆向 CSV/文本取证（`23_RTTI_*.txt`、`23_bt_*.csv`），**0 个 exe/dll** |
| `D:\cs2.25.7` | 实体 | 59,892.3 MB | 4,693 | CS2 25.7 免 Steam 带插件部署（`game\bin\win64\cs2.exe` 2026-11-28 22:38:47、`启动_免steam_带插件.cmd`、多个 `_backup_*` 与 mdmp）；**官方 x64 游戏，与 CS:GO x64 移植无关** |
| `D:\sdk2013_src` | 实体 | 1,277.4 MB | 9,013 | Source SDK 2013 源码（= `links\sdk2013`），无 x64 产物 |
| `D:\ghidra_proj` | 实体 | 754.9 MB | 262 | Ghidra 项目（= `links\ghidra_proj`） |
| `D:\zhuomian\csgobot` | 实体 | 14.4 MB | 27 | bot 相关小工具，无 x64 引擎产物 |
| `D:\zhuomian\weapons_plugin` | 实体 | 2.6 MB | 55 | 武器插件源码，无 x64 引擎产物 |
| `D:\新建文件夹 (7)` | 实体 | 744.6 MB | 16,318 | **完美世界竞技平台**（Electron 客户端），与 CS:GO x64 无关 |
| `D:\csgo2019_src.zip` | 文件 | — | — | 2019 源码压缩包 |

按名称 `*_dsh / x64 / vjolt / csgo / cs2` 全盘定向搜索命中 8 组目录（6 个 Junction + `csgo_x64test_vjolt_r3` + `csgo2019_src\_bak_x64port`），其余为上述补充候选。

---

## 五、可用性矩阵（关键产物核对）

| 工程 | csgo_win64.exe | srcds_x64.exe | server.dll | client_panorama.dll | vphysics(Jolt) | 判定 |
|---|---|---|---|---|---|---|
| `work\fullbuild\csgo_legacy` | ✅ 1,247,232 B / 12-16 13:19:48 | ✅ 450,048 B / 13:18:29 | ✅ 13,199,360 B / 15:55:03 | ✅ 24,862,720 B / 15:55:04 | ✅ 16:50:56–16:51:51（最新） | **最完整、最新，主用** |
| `work\x64test` | ✅ 1,247,232 B / 13:19:48 | ⚠️ 433,152 B / 12-14 07:15:41（旧） | ⚠️ 13,199,872 B / 10:25:34（V127，旧） | ✅ 24,862,720 B / 15:55:04 | ✅ 16:50–16:51 | **可运行验证树**，产物需同步 |
| `D:\csgo_x64test_vjolt_r3` | ✅ 1,247,232 B / 13:19:48 | ✅ 433,152 B / 12-14 07:15:41 | ❌ 部署位缺失（仅试验残留 13,125,632 / 13,356,032 B，12-15） | ❌ 缺失 | ✅ 16:27:38–16:27:41（旧） | **不可直接运行**，仅作历史试验副本 |
| `D:\csgo23_src_probe` | ❌ | ❌ | ❌ | ❌ | ❌ | 纯源码镜像 |
| `D:\csgo2019_src`、`D:\sdk2013_src` | ❌ | ❌ | ❌ | ❌ | ❌ | 纯源码备份 |
| `D:\csgo23_baseline` | ❌（有 32 位 `csgo.exe`） | ❌ | ❌（有 32 位 `engine.dll` 等） | ❌ | ❌ | 32 位基线参照 |
| `D:\zhuomian\csgobak` | ❌ | ❌ | ❌ | ❌ | ❌ | 插件备份，43 个 SourceMod x64 扩展 |
| `D:\cs2.25.7` | `cs2.exe`（官方 x64，11-28） | ❌ | CS2 自有体系 | CS2 自有体系 | — | CS2，非本任务对象 |

**版本信息**：上述 exe/dll 的 `VersionInfo.FileVersion` / `ProductVersion` 全部为空（无 PE 版本资源），版本判断依据为：文件时间戳、字节大小、`PROGRESS.md`（V127 轮次）与 `reports\` 编号报告、构建日志 `*_v143_build.log`（errors=0）。

---

## 六、关键事实与风险提示

1. **Junction 误解风险最高**：`D:\csgo_fullbuild_dsh`、`D:\csgo_x64test_dsh` 等 6 个入口不是副本，删除它们等于删除 harness 内 `work\fullbuild\csgo_legacy`、`work\x64test` 等实体树。
2. **重复占用真实存在但不在 D 根**：`D:\csgo23_src_probe` 与 `harness\links\2023_port`、`D:\csgo2019_src` 与 `links\2019_src`、`D:\sdk2013_src` 与 `links\sdk2013`、`D:\ghidra_proj` 与 `links\ghidra_proj`、`D:\zhuomian\csgo23_bt逆向` 与 `links\2023_reverse`、`D:\csgo23_baseline` 与 `links\2023_baseline` 均为**同规模镜像**（体积/文件数一致），合计约 11.8 GB 可能重复。
3. **`vjolt_r3` 的 32.8 GB 中 29.8 GB 是实体游戏资源**（VPK 副本），而 `x64test\csgo` 用符号链接复用 Steam legacy 资源（0 额外占用）；若需合并所有 x64 项目，两者资源策略不同需先决策。
4. **最新产物只在 `fullbuild`**：`server.dll` 15:55:03、`csgo_win64.exe` 13:19:48、`srcds_x64.exe` 13:18:29、Jolt 16:50–16:51。`x64test` 与 `vjolt_r3` 均落后。
5. `PROGRESS.md` 记载 10:25 版 `server.dll` 为 13,199,872 B（V127），而当前 `fullbuild` 部署位为 13,199,360 B / 15:55:03，说明 15:55 有一次更新的重建，**`PROGRESS.md` 尚未记录该轮**。
6. 遗留问题（`PROGRESS.md`）：Hammer 工具链部分缺产物、VPK v1 内嵌正文读取偏移、换图断连、连续换图后客户端异常终止、Jolt 载具/存档未验证、`D:\csgo_x64test_dsh\csgo\pak01_000.vpk` 为 0 字节占位。

---

## 七、方法与限制

- 体积/文件数：`os.walk` + `os.lstat`，`followlinks=False`，跳过链接自身，不解析 Junction 目标重复计数；Junction 识别以 PowerShell `Attributes=ReparsePoint, LinkType=Junction` 为准（`os.path.islink` 对 Junction 返回 False，不可作为判据）。
- 符号链接识别：`os.path.islink`（harness 内 364 个文件链接全部位于 `work\x64test\csgo\`）。
- 产物判定：仅以磁盘上实际存在的文件 + `lstat` 时间戳/大小为据，未执行任何 exe/dll，不宣称运行结果。
- 版本号：因无 PE 版本资源，未做二进制内部版本解析；如需精确内部版本，应另做 PE 资源/字符串取证。
- 全盘搜索范围：`D:\` 与 `C:\` 根目录及其关键子目录（`D:\zhuomian`、`D:\新建文件夹 (3)`、`D:\steam` 等），系统目录按规则跳过。
- **本报告为只读盘点结果，未对任何文件执行移动、删除、重命名或写入。**
*（内容由AI生成，仅供参考）*
