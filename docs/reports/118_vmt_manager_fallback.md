# 118 · VMT 缓存回退提升到 CustomMaterialManager 与 materialsystem v143 重建

- 日期：2026-12-15
- 关联：报告 117（武器 VMT 缓存回退）、报告 116（VMT 调查）
- 状态：**已将 VMT 缓存未命中回退从武器处理器提升到 materialsystem 的通用管理器；移除客户端专用回退；用 v143 重建并部署 materialsystem.dll 与 client_panorama.dll。移除客户端回退后，`de_dust2` 的 `Couldn't load VMT keyvalues` 仍为 0。**

## 一、背景

- 报告 117 在 `cs_custom_weapon_visualsdata_processor.cpp` 中加入了缓存未命中时的 VMT 文件回退，只覆盖武器自定义材质。
- 遗漏点在共享层：`CCustomMaterialManager::GetVMTKeyValues()` 是武器和服饰自定义材质共用的入口，原先只查启动时由 `resource/vmtcache.txt` 建立的静态映射。回退放在管理器层可以同时覆盖所有调用方，并避免在每个处理器中重复。
- `materialsystem.dll` 此前仍是预构建模块；本轮同时验证它能在 VS2022/v143 下从源码重建。

## 二、源码改动

- `src/materialsystem/custom_material.cpp`：`CCustomMaterialManager::GetVMTKeyValues()` 在缓存未命中时创建 `KeyValues("VertexLitGeneric")`，调用 `LoadFromFile(g_pFullFileSystem, pszVMTName, "MOD")`；成功则返回该 KeyValues（调用方拥有），失败则删除并返回 false。
  - 不把回退结果写回缓存；未命中路径每次会读取文件。当前只用于少数缺失 VMT，避免引入缓存键的生命周期问题。
  - 补丁：`work\src_backfill\custom_material_vmt_fallback.patch`。
- `src/game/client/cstrike15/cs_custom_weapon_visualsdata_processor.cpp`：撤销报告 117 的客户端专用回退，恢复为只调用管理器；`client_panorama.dll` 重新编译。
- 两个工程均以 VS2022 BuildTools v143、Release|x64 构建，关闭 PreBuild/PostBuild/PreLink 事件。

## 三、构建与部署

- `materialsystem_win64.vcxproj`：`MATERIALSYSTEM_EXIT=0`。
  - 新 `materialsystem.dll`：1,171,456 字节，SHA-256
    `791bdf0a9ae83c993d4e63eb41e9bf698f030a630413aa053e2c1d5eb01e7677`。
  - 旧版：1,158,144 字节，`ebb575ba9eb32b65cdd5be02504dc924a6af2ea375665c618180c5b32a37545e`，已备份。
- `client_panorama_win64.vcxproj`：最终 `CLIENT_FORCE_EXIT=0`。
  - 新 `client_panorama.dll`：24,840,704 字节，SHA-256
    `affde480289b34c9d5be1e198079ee1878c92dcbf97d3c9465dba58fa652ca54`。
  - 上一版（含客户端专用回退）：`fe914bb9...`，已备份。
  - 注意：恢复源文件后首次增量构建未重新编译该 cpp（恢复文件的时间戳较旧），输出仍是 `fe914b...`；刷新该源文件时间戳后重建才得到 `affde480...` 并在实机验证中使用。

## 四、验证

- 测试条件：官方 `resource/vmtcache.txt` 保持原始状态（无新增条目）；`client_panorama.dll` 已移除客户端专用回退；`materialsystem.dll` 为新构建。
- `de_dust2` 40s：
  - 进程加载新 `materialsystem.dll`；日志 42,925 字节/805 行；
  - `Couldn't load VMT keyvalues` **0**、`knife_skeleton` 0、`Error parsing BotProfile.db` 0、Rank 未知属性 0、`PNG load error` 0、`Engine Error` 0、`Host_NewGame` 2、`de_dust2` 8、`Unable to localize` 36、phonon 1。
- 官方 `resource/vmtcache.txt` SHA-256 仍为
  `289099478ff79d6c2999ae25443e44e676dcd3b90f785e1912cb68c5c22cc63`（24,813 字节）。
- 验证后无残留 `csgo_win64`/`srcds_x64` 进程。
- 服饰路径共享同一管理器入口，代码上已被覆盖；本轮日志没有服饰自定义材质缓存未命中，因此未单独观测服饰告警。

## 五、C7 连续换图/退出复现探测（未修复）

- 发现无键鼠的连续换图方法：命令行 `+exec` 执行只含 `map` 的配置链，可以让引擎顺序加载多张地图。
- 本轮证据：
  - 两图配置链（`de_dust2`、`de_inferno`）在 45s 内存活，日志显示 `Host_NewGame`=2、最终 `de_inferno`；进程仍在运行。
  - 配置末尾追加 `quit` 时，客户端在进图前以退出码 0 结束（约 8.24s，`Host_NewGame`=0），不构成退出崩溃复现。
  - 三图配置链运行 70s 后进程仍在；对其主窗口调用 `CloseMainWindow()` 返回 true，但 30s 内未退出，随后被强制结束。无崩溃转储，最终日志无 `Ignoring command`/`too many commands` 记录；最终日志可见 `Host_NewGame`=2、`de_mirage` 字样。
- 结论：仍未复现报告 115 所述“命令过多断开/换图后退出异常”。要触发正常退出，需要 RCON/`point_clientcommand` 在换图后发送 `quit`，或真实 UI 操作；`+exec` 配置链可作为后续多图测试载体。
- 探针 cfg 与日志：`work\x64test\mapchange_probe2`。

## 六、边界

- 回退只在自定义材质管理器层生效；其他 materialsystem VMT 加载路径不变。
- 回退结果不缓存，每次未命中会重新从磁盘/VPK 读取 VMT。
- 其余本地化/材质/未知 cvar 告警、服饰涂装视觉确认、连续换图/退出异常、Retakes/新盾、DeepStats、VPhysics-Jolt、VPK v1、真实 NVAPI/Steam Audio、V1/V2/V4/V5、V6 数值回退、V7/V8/V10 回填仍未完成。
- 目标“23版x64全面补齐”尚未达到，保持 active。

## 七、产物

- `work\src_backfill\custom_material_vmt_fallback.patch`
- `work\x64test\vmtmanager\materialsystem.dll`、`materialsystem.dll.prefix`
- `work\x64test\vmtmanager\client_panorama.dll`、`client_panorama.dll.prefix`
- `work\x64test\vmtmanager\build_materialsystem.log`、`build_client_panorama_final.log`
- `work\x64test\vmtmanager\console_dedust2_after_manager_only_20261215.log`
- `work\x64test\vmtmanager\round27_vmtmanager_summary.txt`、`vmtmanager_evidence.csv`
- `work\x64test\mapchange_probe2\`（本轮 cfg 与多图探测日志）
