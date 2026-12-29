# CS:GO 2023 Legacy 进度

## 当前状态（主体 2026-12-16，补记至 2026-12-20）

- x64 主线（客户端 + 专服 + engine/engine_ds + materialsystem + shaderapidx9 + panorama + audio 链路）已全部编译通过，进入「可进图、持续打玩法补丁」阶段。最后两轮构建日志 `server_v143_build.log`、`client_panorama_v143_build.log` 均 errors=0。
- 2026-12-16 10:25 产出：`server.dll` 13,199,872 B（SHA256 8EBDA6DB…BE18E）、`client_panorama.dll` 24,862,720 B（SHA256 BD4BA12A…5CDE35）。
- 上述 V127 产物已于 2026-12-16 12:04 前完成部署到运行目录 `D:\csgo_x64test_dsh\csgo\bin\x64`，部署后 SHA256 与源产物逐字节一致。原 10:20 / 09:48 版本已备份为 `server.dll.bak_preV127_20261216`、`client_panorama.dll.bak_preV127_20261216`，可一键回滚。
- 部署后专服冒烟通过：`srcds_x64.exe -game csgo +map de_dust2 -insecure` 正常加载 de_dust2、完成 VPK 哈希装载、离线 Steam 接口初始化成功、`SteamDatagramServer_Init succeeded`，25 秒运行未崩溃（内存约 583 MB），最后停在 `Server is hibernating` 等待玩家。
- `phonon.dll`（103,424 B）已从 `D:\csgo_x64test_dsh\bin\x64` 回补到主工程 `D:\csgo_fullbuild_dsh\game\bin\x64`，主工程运行目录不再缺该桩。
- 运行验证副本 `D:\csgo_x64test_dsh` 已累积 118 个版本化验证目录（v2 → v127），覆盖最长一段时间（12-15 20:16 ~ 12-16 10:26）的逐轮修复证据。
- 2026-12-30 补记：12-17~12-20 的 engine/server/client_panorama/vjolt 产物与源码已恢复归档（`07_增量归档_1217_1220`），此前缺口已闭合；完整工作树（`D:\新建文件夹 (3)\deepseek-harness\default-workspace\work`）仍不存在，源码回填 patch 仅能按报告重建。

## 近期节点

### 2026-12-14
- x64 预编译库全面落地于 `src\lib\public\x64`：`gcsdk.lib` 17,683,968 B、`matchmakingbase.lib` / `matchmakingbase_ds.lib`、`joltphysics_sse2.lib`、`panorama_s1wrapper.lib` 等 50+ 库全部产出。
- `src\gcsdk\Release\x64` 已生成完整 obj 集合与 `gcsdk.lib.recipe`，gcsdk 走的是「自行编译」而非外部 LFS 指针。

### 2026-12-15
- V 系列验证轮次密集推进：phonon guard（audio 侧兜底）、vaudio_celt / vaudio_miles / vaudio_speex、botprofile / botrank、c7 dedicated 换图链路、c10 workerref、clientbuild 回归日志等落在 `D:\csgo_x64test_dsh` 各子目录。
- engine.dll / engine_ds.dll / materialsystem.dll / panorama.dll / stdshader_dx9.dll 等迭代产物均归档了 `.bak_pre*` 备份。

### 2026-12-16
- 10:25 V127 构建完成（V8 重生队列 / 重生倒计时告警逻辑），evidence 见 `D:\csgo_x64test_dsh\v127_v8_respawn_warning\`。
- 12:04 完成部署与专服冒烟（见上）。

### 2026-12-17
- `engine.dll`（7,546,368 B，SHA256 F924D2BE…5E5C2）与 `server.dll`（13,199,360 B，SHA256 3EE3ABA4…33533）重建，16:36–16:37 产出，备份留存于 `csgobak\srccvar_x64_20261220`。

### 2026-12-20
- 17:15–18:41 client_panorama 二进制层拆除第一人称腿部：`C_CSPlayer::ShouldDrawFirstPersonLegs`（RVA 0x3B2380）入口短路为 `xor eax,eax / nop`（文件偏移 0x3B179D，3 字节，`FF 50 68` → `31 C0 90`），patch 后 SHA256 FA557BE5…15903；ConVar `cl_player_legs`（RVA 0x577DD20，构造 thunk 0x2B540，默认值 "1"）保留但渲染已无效果。完整备份与一键回滚脚本在 `csgobak\client_panorama_x64_backup_20261220`。
- 22:47 `server.dll` V128：新增 `sv_rethrow_last_grenade`（"Emit the last grenade thrown on the server."），13,199,360 B，SHA256 75F982BF…0CE15。
- 23:02 `engine.dll` V129：7,546,880 B，SHA256 47013A55…7AD09，新增 lobby voip stream 音量与内嵌流视频播放状态相关项。
- 19:16–23:36 vjolt r9 轮次：`vjolt_collide.cpp`、`vjolt_collide_trace.cpp`、`vjolt_environment.cpp/h`、`vjolt_interface.cpp`、`vjolt_keyvalues_schema.cpp`、`vjolt_querymodel.cpp`、`vjolt_util.h` 逐轮改动并重编三指令集变体；终版 avx2 1,924,096 B（23:36:07）、sse2 2,041,856 B（23:35:52）、sse42 1,943,552 B（23:36:00）。

#### 补记说明（2026-12-30）
- 上述 12-17~12-20 产物此前未进成果库、未写本文件；2026-12-30 已从 `csgobak` 残留备份恢复并归入 `01_成果库_csgo_x64_work_results\07_增量归档_1217_1220`，含 SHA256 清单、vjolt 终版源码 57 文件、`cs_gamerules_V128.patch`（49 hunk / +1121 / -43）。
- `snd_dma.cpp.orig` 与上游基线逐字节一致（diff=0），确认未改动，仅作备份留存。

## 遗留问题

- Legacy 活动面板仍有 API 和本地化告警。Retakes 与新版盾牌缺少服务端玩法。DeepStats 目前读取本地缓存。
- 连续换图可能因「向服务器发送命令过多」断开，具体触发命令待确认。
- 连续换图后直接退出客户端仍可能异常终止。
- 物理引擎模块并未完全根据 CSGO 修复，有待继续完善，实体穿模仍然存在可能。当前 vphysics 为 vjolt（Jolt 后端）实现，非 23 版 IVP 内核还原。原版 32 位 vphysics 的 ivp_* 函数已完成函数体级定名，但接口使用点、无静态调用边函数、变体类型标签、区间逐函数定名仍在缺口内。
- 预编译 vpklib 的 VPK v1 内嵌正文读取有偏移问题。Legacy 官方包使用的 VPK v2 已通过挂载和读取回归。
- 非循环 WebM 播完后直接 Play 无法从头播放。Panorama 视频控件的「后退 15 秒」仍需修正。
- VPhysics-Jolt 的载具和存档行为待验证。
- `gcsdk_gc.lib` 文件名缺失：`src\lib\public\x64\gcsdk.lib`（17.68 MB，真实编译产物）已就位，`gcsdk_gc.lib` 在 2019 泄漏源码 lib 目录中仅剩 133 B LFS 指针。`tools\check_x64_inputs.ps1` 的 25 项检查中唯一缺失项即此项，实际链接由 `gcsdk.lib` + `gcsdk_shims.lib` 承担，不影响 server/client。
- Hammer 工具链未落地：`hammer_dll.dll`、`hammer_launcher`、`mxtoolkitwin32`、`FileSystemOpenDialog.dll` 均无产物，仅有 `fgdlib.lib`、`mxtoolkitwin32.lib`、`vmt.dll`。不影响跑游戏，影响地图编辑。
- 运行期资源告警（2026-12-16 专服冒烟实证）：`sprites/parachutepack_icon.vmt` / `outofammo_icon.vmt` / `survival_warmup.vmt` / `survival_mission.vmt` / `survival_remaining.vmt` 五项 CRC 失败；`Snowball.Bounce`、`Survival.VO.Taunt4a`、`balkan_epic_blank` 三个音效脚本缺失；`w_knife_ghost_dropped.mdl`、`patch_envelope02.mdl` 加载失败；`tm_jungle_raider_body_varianta` 材质 `$phongboost` 重复定义；`server.cfg`、`gamemode_casual_server.cfg` 不存在；`bspconvar_whitelist.txt` 内 16 条 cvar 缺项。
- `DRASTIC MEMORY OVERFLOW: Fell out of small block heap!` 在 12-15 以来的历史日志中普遍存在（数十份日志均可见），属既有引擎小内存块现象，非 V127 引入，暂列为观察项。
- `D:\csgo_x64test_dsh\csgo\pak01_000.vpk` 为 0 字节占位文件。
