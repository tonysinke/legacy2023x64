# 122 · Panorama blend mode 0 兼容修复（stdshader_dx9）

- 日期：2026-12-15
- 关联：报告 119（告警分类）、报告 121（Olezen 材质覆盖）
- 状态：**已修复。两份 Panorama shader 将未设置的 blend mode 0 归入现有 alpha 混合分支，重建并部署 `stdshader_dx9.dll`；`Invalid blend mode (0) using pan_dx 0` 由 32→0。**

## 一、问题

- 2023 的 Panorama 材质部分把 `$blendmode` 留为 0；2019 的 `panorama_cshader.cpp`/`panoramafancy_cshader.cpp` 的 BlendState 枚举从 `BLENDSTATE_ALPHA=1` 开始，switch 没有 0 分支，进入 default 后打印 `Invalid blend mode (0) using pan_dx 0`。
- default 分支原本就使用 SrcAlpha/OneMinusSrcAlpha 混合，与 `BLENDSTATE_ALPHA` 相同；因此把 0 明确归入 alpha 不会改变现有渲染行为。

## 二、源码修改

- `src\materialsystem\stdshaders\panorama_cshader.cpp`
- `src\materialsystem\stdshaders\panoramafancy_cshader.cpp`
- 在两文件的 `case BLENDSTATE_ALPHA:` 之前加入：
  ```cpp
  case 0: // Unset blend state in 2023 Panorama materials: use default alpha blending.
  ```
- 其余非法 blend mode 仍会走 default 并输出告警。
- 补丁：`work\src_backfill\stdshader_blend0.patch`。

## 三、构建与部署

- 使用 VS2022/v143 重建 `src\materialsystem\stdshaders\stdshader_dx9_win64.vcxproj`，`STDSHADER_EXIT=0`。
- 新 `stdshader_dx9.dll`：1,402,368 字节，SHA-256
  `25a57915c2c832d247958991041101bd762b9f85efbe8d13eb03591ae9c0147c`。
- 旧版：1,385,472 字节，SHA-256
  `5fb6f036712173378d0486ae15151d159333002a6857658e1ef32f2b40134900`，已备份为 `stdshader_dx9.dll.bak_preBlend0_20261215`。
- 测试运行进程模块列表确认加载了 `D:\csgo_x64test_dsh\bin\x64\stdshader_dx9.dll`。

## 四、验证

- 修复前（round 30 的 `de_dust2` 日志，覆盖层已启用）：`Invalid blend mode` **32**、`Engine Error` 0、`Host_NewGame` 2。
- 修复后（`de_dust2` 40s，覆盖层仍启用）：
  - 日志 38,620 字节/730 行；
  - `Invalid blend mode` **0**、`Engine Error` 0、`Host_NewGame` 2、`de_dust2` 8；
  - `m4a4_sil` not found 0（报告 121 覆盖层），`m4a4`/`5` 各 1、`Couldn't load VMT keyvalues` 0。
- 验证后无残留 `csgo_win64`/`srcds_x64` 进程。
- 本轮未改官方 VPK、官方 DLL、`vmtcache.txt` 或 2023 数据。

## 五、M4A4 自定义涂装调查（未修复，记为 C11）

- 官方 `scripts/items/items_game.txt` 的 `weapon_m4a1` `paint_data` 仍为：
  `Name rif_m4a1`（无 `OrigMat`/`FolderName`）。
- 2023 的 `models/weapons/v_rif_m4a1.mdl` / `w_rif_m4a1.mdl` 已改为 Olezen 目录，材质槽为 `M4A4`（引擎匹配为 `m4a4`）、`5`、`m4a4_sil`；不包含 `rif_m4a1`。
- 旧 `materials/models/weapons/v_models/rif_m4a1/rif_m4a1.vmt` 为 452 字节的有效 VMT，`materials/models/weapons/customization/rif_m4a1/rif_m4a1.vmt` 为 1,085 字节的有效 patch；0 字节的是 `customization/rif_m4a1/rif_m4a1_decal_*.vmt` 等贴花 VMT。此前“旧 VMT 为 0 字节”的说法已由报告 123 纠正。
- 2019 `econ_item_view.cpp` 用期望基名匹配模型材质；找不到时打印
  `Original material not found! Name: rif_m4a1`，该 Processor 不会被加入自定义材质列表。M4A4 自定义涂装因此可能无法生成自定义材质；本轮未改动该映射，需对照官方 2023 引擎的基名/模型材质规则或谨慎实现兼容映射。

## 六、边界

- 本修复只处理 blend mode 0 的兼容告警，未实现 2023 新增的视觉混合模式。
- 65 条运行时 sticker 材质重复变量、旧 VGUI 材质/本地化、C9 混合大小写 VPK、C10 启动间歇崩溃、C11 M4A4 自定义涂装映射仍未完成。
- 目标“23版x64全面补齐”尚未完成，保持 active。

## 七、产物

- `work\src_backfill\stdshader_blend0.patch`
- `work\x64test\stdshaderblend\stdshader_dx9.dll`、`stdshader_dx9.dll.prefix`
- `work\x64test\stdshaderblend\build_stdshader.log`
- `work\x64test\stdshaderblend\console_dedust2_after_blend0_20261215.log`
- `work\x64test\stdshaderblend\console_before_blend0_20261215_185849.log`
