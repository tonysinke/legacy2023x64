# 117 · 武器自定义材质 VMT 缓存未命中回退

- 日期：2026-12-15
- 关联：报告 116（`knife_skeleton.vmt` 调查）、报告 115（兼容告警清理）
- 状态：**已修复：武器自定义材质处理器在 `vmtcache.txt` 缓存未命中时，直接通过文件系统加载原 VMT KeyValues。本次 `de_dust2` 日志中的 24 条 `Couldn't load VMT keyvalues`（`knife_outdoor` 18、`knife_canis` 6）降为 0；官方 `vmtcache.txt` 保持原始内容与哈希，最终修复为纯客户端代码改动。**

## 一、问题

- 日志：
  `Warning! Couldn't load VMT keyvalues: materials/models/weapons/v_models/...vmt`
  来源是客户端 `src\game\client\cstrike15\cs_custom_weapon_visualsdata_processor.cpp:321` 的
  `CCSWeaponVisualsDataProcessor::GenerateCustomMaterialKeyValues()`。
- 它调用 `materials->GetCustomMaterialManager()->GetVMTKeyValues(GetOriginalMaterialName(), &pVMTKeyValues)`；`CCustomMaterialManager` 只在启动时按 `resource/vmtcache.txt` 列表把 VMT 预处理进内存映射（`custom_material.cpp:245-267`），`GetVMTKeyValues` 只查该映射（291-302），没有文件回退。
- 官方 `vmtcache.txt` 未包含全部 2023 刀具 VMT；修复前 round 24 日志有 24 条缓存未命中：`knife_outdoor` 18、`knife_canis` 6（更早日志中还出现过 `knife_skeleton`，同属此路径）。

## 二、最终修复

- 在 `cs_custom_weapon_visualsdata_processor.cpp` 的缓存查询失败后增加回退：
  ```cpp
  if ( !bVMTExists )
  {
      KeyValues *pFallbackVMT = new KeyValues( "VertexLitGeneric" );
      if ( pFallbackVMT->LoadFromFile( g_pFullFileSystem, GetOriginalMaterialName(), "MOD" ) )
      {
          pVMTKeyValues = pFallbackVMT;
          bVMTExists = true;
      }
      else
      {
          pFallbackVMT->deleteThis();
      }
  }
  ```
- 不修改 `vmtcache.txt`，不修改官方安装；未命中时返回的 KeyValues 与缓存路径的 `MakeCopy()` 一样由调用方拥有。仅覆盖**武器**自定义材质路径；`cs_custom_clothing_visualsdata_processor.cpp` 仍只查缓存。
- 补丁：`work\src_backfill\weapon_vmt_fallback.patch`。

## 三、构建与部署

- 只重建 `client_panorama_win64.vcxproj`（VS2022/v143，`BuildProjectReferences=false`），`CLIENT_PANORAMA_EXIT=0`。
- 新 `client_panorama.dll`：24,840,704 字节，SHA-256
  `fe914bb95a6fc8c6d1b49270fab89746877725b7f8de8f04ee5ef164e4ef7ecc`。
- 旧版 `02146d591d43f002c410c399f4f0d42e6cca0a008b948c123d8749344c247ef9` 已备份为 `client_panorama.dll.bak_preVmtFallback_20261215`；新 DLL 已部署到测试运行。
- server、panorama、video/audio 模块本轮未改。

## 四、验证

- **修复前**（round 24 的 `de_dust2` 日志，官方 vmtcache 原始状态）：
  - 43,205 字节/797 行；`Couldn't load VMT keyvalues` **24**（`knife_outdoor` 18、`knife_canis` 6）；`Host_NewGame` 2、`Engine Error` 0。
- **修复后**（官方 `vmtcache.txt` 保持原始状态，无 skeleton 条目；`de_dust2` 40s）：
  - 进程存活，加载新 `client_panorama.dll`；40,870 字节/777 行；
  - `Couldn't load VMT keyvalues` **0**、`knife_skeleton` 0、`Error parsing BotProfile.db` 0、Rank 未知属性 0、`PNG load error` 0、`Engine Error` 0、`Host_NewGame` 2、`de_dust2` 8、`Unable to localize` 36、phonon 1。
- 验证后无残留 `csgo_win64`/`srcds_x64` 进程。
- 未对自定义武器涂装的实际外观做截图/视觉确认；仅验证材质 KeyValues 回退路径和日志。

## 五、官方数据路径与恢复记录（重要）

- 调查中先尝试给 `resource/vmtcache.txt` 添加 skeleton 条目；随后发现测试运行 `D:\csgo_x64test_dsh\csgo\resource` 是指向官方
  `D:\steam\steamapps\common\csgo legacy\csgo\resource` 的 **Junction**，因此该实验实际改动了官方文件。
- 已立即从修改前备份恢复官方 `vmtcache.txt`：
  - 24,813 字节；
  - SHA-256 `289099478ff79d6c2999ae25443e44e676dcd3b90f785e1912cb68c5c22cc63`，与修改前备份一致；
  - 文件中无 `knife_skeleton` 条目。
- 最终提交的修复不依赖该资源实验，只改客户端 DLL；证据目录保留 `official_vmtcache_integrity.txt` 和实验日志 `console_vmtcache_experiment_after_override.log`（不用于最终验证）。
- 测试运行 `csgo\materials` 也是指向官方目录的 Junction；后续资源试验禁止直接写入 `csgo\resource`/`csgo\materials`。

## 六、边界与下一步

- 仅武器自定义材质路径获得回退；服饰处理器的同类缓存未命中尚未加回退，也尚未做涂装外观视觉验证。
- 其他本地化/材质/未知 cvar 告警仍存在；连续换图退出异常、Retakes/新盾服务端玩法、DeepStats、VPhysics-Jolt、VPK v1、真实 NVAPI/Steam Audio、V1/V2/V4/V5、V6 数值回退、V7/V8/V10 回填仍未完成。
- 目标“23版x64全面补齐”尚未达到，保持 active。

## 七、产物

- `work\src_backfill\weapon_vmt_fallback.patch`
- `work\x64test\vmtfallback\client_panorama.dll`、`client_panorama.dll.prefix`
- `work\x64test\vmtfallback\build_client_panorama.log`
- `work\x64test\vmtfallback\console_pre_vmtfallback_round24.log`、`console_dedust2_after_vmtfallback_20261215.log`
- `work\x64test\vmtfallback\official_vmtcache_integrity.txt`、`console_vmtcache_experiment_after_override.log`
- `work\x64test\vmtfallback\round25_vmtfallback_summary.txt`、`vmtfallback_evidence.csv`
