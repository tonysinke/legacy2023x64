# 源码级改动（Source-Level Changes）

本目录收录 **本机在 CS:GO Legacy 2023 x64 移植过程中产生的源码级改动**，均为纯文本补丁与源码文件，不含任何编译产物、Valve 二进制或官方资源。

原产出目录 `D:\csgo_x64\01_成果库_csgo_x64_work_results\` 与本机四套源码镜像（`06_`–`09_`）已通过 `.gitignore` 排除，理由见 [docs/PUBLIC_RELEASE_AUDIT.md](../docs/PUBLIC_RELEASE_AUDIT.md)。

---

## 目录结构

```
src_changes/
├── README.md
├── 01_patches/                      玩法与引擎源码补丁（unified diff）
│   ├── cs_gamerules_V128.patch                      71,441 B
│   ├── v54_squad_wipe_event.patch                      643 B
│   ├── v54_survival_localization_tokens.patch          610 B
│   ├── v55_hud_localization_fallback.patch           1,267 B
│   ├── v55_squad_wipe_clientprint.patch                406 B
│   └── v56_survival_demotion_event.patch               601 B
└── 02_vjolt_src/
    └── vjolt_src_20261220_final/    vjolt 碰撞后端最终版源码（54 文件 + compat/）
```

合计 64 个文件 / 708.1 KB。

---

## 01_patches

### cs_gamerules_V128.patch

来源：`01_成果库_csgo_x64_work_results\07_增量归档_1217_1220\05_源码补丁\`

- 目标文件：`src/game/shared/cstrike15/cs_gamerules.cpp`
- 规模：**49 个 hunk，+1,121 / −43 行**
- 对照基线：上游 `cstrike19_src` 的 `csgo_legacy` 分支
- 对应产物：`server_V128.dll`（SHA256 `75F982BF75224CCFF5B1C4113C10788C3946AB3BD3529105F22DB64925F0CE15`）

内容为补齐 Legacy 2023 服务端缺失的 ConVar 与规则实现，涉及：

- 热身转冻结时间延迟 `sv_warmup_to_freezetime_delay`
- 地图名自动 cfg `sv_autoexec_mapname_cfg`
- 团队死斗 / 军备竞赛医疗针击杀数 `mp_tdm_healthshot_killcount`、`mp_ggprogressive_healthshot_killcount`
- 手雷数量上限补齐（bumpmine / breachcharge 等）
- 生存模式与小队事件相关逻辑

应用方式（在 `cstrike19_src` 工作树根目录）：

```bat
git apply --check src_changes/01_patches/cs_gamerules_V128.patch
git apply src_changes/01_patches/cs_gamerules_V128.patch
```

### v54 / v55 / v56 系列补丁

来源：`01_成果库_csgo_x64_work_results\04_版本快照_v54-v127\`

| 补丁 | 对应版本目录 | 内容 |
|---|---|---|
| `v54_squad_wipe_event.patch` | `v54_squad_wipe_event` | 小队全灭事件 |
| `v54_survival_localization_tokens.patch` | `v54_squad_wipe_event` | 生存模式本地化 token |
| `v55_hud_localization_fallback.patch` | `v55_squad_wipe_print` | HUD 本地化回退 |
| `v55_squad_wipe_clientprint.patch` | `v55_squad_wipe_print` | 小队全灭客户端打印 |
| `v56_survival_demotion_event.patch` | `v56_survival_demotion` | 生存模式降级事件 |

**重要说明**：V54–V127 共 74 个版本目录，其中仅上述 5 个版本保留了 `.patch` 形式的源码改动；其余版本在原归档中**只保留编译后的 `.dll` 与构建日志，源码未留存**（原工作树 `D:\csgo_fullbuild_dsh` 为 junction，目标目录已失效）。该缺口已记录在 `docs/PROGRESS.md`。

---

## 02_vjolt_src

来源：`01_成果库_csgo_x64_work_results\07_增量归档_1217_1220\04_vjolt源码_1220_最终\`

- 上游基础：VPhysics-Jolt 移植分支
- 最终覆盖：`vjolt_object.cpp`、`vjolt_interface.cpp`（2026-12-20 23:35 终版）
- 附带工程文件：`vphysics_jolt_avx2.vpc`、`vphysics_jolt_sse2.vpc`、`vphysics_jolt_sse42.vpc` 及对应 `_win64.vcxproj`
- `compat/` 目录：`better_winlite.h`、`branch_overrides.h`、`compat_asw.h`、`compat_sdk2013.h`

对应已编译产物（**不在本仓库**）：`vphysics_jolt_avx2.dll` / `_sse2.dll` / `_sse42.dll`。

该目录已排除原归档中的 `Release_AVX2` / `Release_SSE2` / `Release_SSE42` 编译输出与 `_vpc_` 中间目录。

---

## 未收录内容及原因

| 内容 | 位置 | 未收录原因 |
|---|---|---|
| 10 个 `*.orig` Valve 原文件副本 | `07_增量归档\01_游戏模块_x64`、`12_逆向_csgo23_bt逆向\patch_backup_20261214` | Valve 来源完整源文件，不宜公开分发 |
| 四套源码镜像（`06_`–`09_`） | `D:\csgo_x64\` | 上游与 Valve 源码副本，非本项目产出 |
| 编译产物 dll / exe / pdb | 各归档目录 | 二进制，超 GitHub 单文件与仓库容量限制 |
| Ghidra 逆向数据库 | `11_逆向_ghidra_proj` | 748.5 MB，且为逆向数据 |

---

## 相关文档

- [docs/PROGRESS.md](../docs/PROGRESS.md) — 移植进度总账
- [docs/PUBLIC_RELEASE_AUDIT.md](../docs/PUBLIC_RELEASE_AUDIT.md) — A/B/C 分层审计
- `docs/reports/` — 92–248 号开发报告
