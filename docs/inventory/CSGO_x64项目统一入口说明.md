---
AIGC:
    Label: "1"
    ContentProducer: 001191440300708461136T1XGW3
    ProduceID: 236021e9d3b6d35e9035f1c23f28aea0_9cff6249f94e11f1aa13525400ffa3eb
    ReservedCode1: V85ovN7EcfR4snNlE2JpYuMkZXr8g/E4IhcryrUCaylGARSn2oYR4Q0ati90LVfR9X2UCZ3pq+hswK/tSxUYNmzxOJnSVSmdCzqZF4lxGrTeqVgTUF3q8BaUKnSrXcM/B2eQmpBpm3QDXKI8xHk6NYNn2cLJCRTFb0dSywRR4qx+g4wsTqn86j9rdy4=
    ContentPropagator: 001191440300708461136T1XGW3
    PropagateID: 236021e9d3b6d35e9035f1c23f28aea0_9cff6249f94e11f1aa13525400ffa3eb
    ReservedCode2: V85ovN7EcfR4snNlE2JpYuMkZXr8g/E4IhcryrUCaylGARSn2oYR4Q0ati90LVfR9X2UCZ3pq+hswK/tSxUYNmzxOJnSVSmdCzqZF4lxGrTeqVgTUF3q8BaUKnSrXcM/B2eQmpBpm3QDXKI8xHk6NYNn2cLJCRTFb0dSywRR4qx+g4wsTqn86j9rdy4=
---

# CS:GO x64 项目统一入口说明

生成时间：2026-12-16
统一父目录：`D:\csgo_x64_projects`

## 一、父目录结构

```
D:\csgo_x64_projects\
├── CSGO_x64_fullbuild   → Junction → D:\新建文件夹 (3)\deepseek-harness\default-workspace\work\fullbuild\csgo_legacy
├── CSGO_x64_test        → Junction → D:\新建文件夹 (3)\deepseek-harness\default-workspace\work\x64test
└── CSGO_x64_vjolt_r3    → Junction → D:\csgo_x64test_vjolt_r3
```

三个入口均为目录 Junction，指向原有实体目录。**原始数据一件未移动、未复制、未删除**，因此构建脚本内的绝对路径、D 根 `*_dsh` Junction、工程依赖链全部保持原状，不会因整理动作失效。

## 二、三个工程可用性判定

| 工程 | 体积 / 文件数 | 性质 | 可用性 |
|---|---:|---|---|
| CSGO_x64_fullbuild | 5,162 MB / 17,055 | 源码 + 全量构建输出树 | **可用（最完整、最新）**，但缺完整 VPK 资源，不能脱离资源单独开局 |
| CSGO_x64_test | 14,198 MB / 4,262 | 精简运行测试树，`csgo\` 下 364 个 VPK 为符号链接指向 Steam 原版目录 | **可运行**，但部署位 `server.dll` 落后（V127 10:25 版） |
| CSGO_x64_vjolt_r3 | 32,790 MB / 1,531 | 实体副本树，VPK 为实体拷贝 | **不可直接运行**：`csgo\bin\x64` 缺 `server.dll` 与 `client_panorama.dll` |

## 三、关键产物时间戳（12-16）

### CSGO_x64_fullbuild（路径相对工程根）

| 产物 | 路径 | 大小 | 时间 |
|---|---|---:|---|
| server.dll | `game\csgo\bin\x64\server.dll` | 13,199,360 B | 15:55:03 |
| client_panorama.dll | `game\csgo\bin\x64\client_panorama.dll` | 24,862,720 B | 15:55:04 |
| engine.dll | `game\bin\x64\engine.dll` | 7,546,368 B | 16:04:09 |
| materialsystem.dll | `game\bin\x64\materialsystem.dll` | 1,171,456 B | 16:27:14 |
| vphysics_jolt_avx2.dll | `game\bin\x64\vphysics_jolt_avx2.dll` | 1,890,304 B | 16:50:56 |
| hammer_dll.dll | `game\bin\x64\hammer_dll.dll` | 11,356,672 B | 15:55:09 |
| srcds_x64.exe | `src\dedicated_main\Release\x64\srcds_x64.exe` | 450,048 B | 13:18:29 |
| csgo_win64.exe | `src\launcher_main\Release\x64\csgo_win64.exe` | 1,247,232 B | 13:19:48 |

三变体 Jolt（avx2 / sse2 / sse42）均在 `game\bin\x64\`，16:50–16:51 批。

### CSGO_x64_test（运行树，路径相对 `csgo\`）

| 产物 | 大小 | 时间 | 备注 |
|---|---:|---|---|
| `bin\x64\server.dll` | 13,199,872 B | 10:25:34 | V127 版，**落后于 fullbuild** |
| `bin\x64\client_panorama.dll` | 24,862,720 B | 15:55:04 | 与 fullbuild 同批 |
| `csgo_win64.exe` | 1,247,232 B | 13:19:48 | 与 fullbuild 同批 |
| `srcds_x64.exe` | 433,152 B | 12-14 07:15:41 | 旧 |

## 四、注意事项（重要）

1. **不要直接移动或删除父目录下的三个 Junction 入口**，也不要移动它们指向的实体目录。删除 Junction 指向的实体树等于销毁工程。
2. D 根已有的 `csgo_fullbuild_dsh`、`csgo_x64test_dsh` 及 excwatch / phononbuild / snsbuild / videobuild 六个 Junction 仍然有效，与新建父目录互为两条访问路径，不冲突。
3. `CSGO_x64_test\csgo\` 下 364 个 VPK 是从 `D:\steam\steamapps\common\csgo legacy\csgo` 建立的符号链接，**不要对 Steam 端执行验证文件完整性**，否则链接目标被 Steam 覆盖会连带影响。
4. `CSGO_x64_fullbuild` 缺完整 VPK，若要实机跑图必须与 `CSGO_x64_test` 的资源层配合使用。
5. 所有 exe/dll 的 PE 版本资源为空，版本无法从文件属性读取，只能依据时间戳、字节大小与 `PROGRESS.md`（记录到 V127）判定。`PROGRESS.md` 尚未记录 15:55 这一轮重建。

## 五、待确认的后续动作

- 是否将 fullbuild 的最新 `server.dll`（15:55:03，13,199,360 B）同步到 `CSGO_x64_test\csgo\bin\x64`，让运行树升到最新版；
- 是否补齐 `CSGO_x64_vjolt_r3` 缺失的 `server.dll` 与 `client_panorama.dll` 使其可运行；
- 是否把父目录物理迁移落位（需同步改写全部 Junction 与脚本内绝对路径，风险较高，不建议）。
*（内容由AI生成，仅供参考）*
