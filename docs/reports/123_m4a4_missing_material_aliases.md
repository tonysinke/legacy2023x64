# 123 · M4A4 缺失材质槽位解析与小写别名覆盖

- 日期：2026-12-15
- 关联：报告 121（Olezen 小写覆盖）、报告 122（C11 调查）
- 状态：**已解析 v_rif_m4a1.mdl 的三个实际材质槽位；官方 VPK 只有 `m4a4_sil`，缺失主枪体和弹壳槽位。extra-pak 增加两份可选别名 VMT 后，三条 M4A4 缺失材质告警 3→0。别名是兼容规避，不是 C9 的 VPK 大小写根修复；自定义涂装映射 C11 仍未解决。**

## 一、MDL 材质分析

- 从官方 `pak01_dir.vpk` 提取 `models/weapons/v_rif_m4a1.mdl`（35,888 字节，IDST v49）。
- `studiohdr_t`：`numtextures=3`，`textureindex=24068`，`numskinref=3`，`numskinfamilies=1`，`skinindex=24264`，`numbodyparts=8`，`bodypartindex=21188`。
- 材质表（`mstudiotexture_t`，64 字节步长）：

| 索引 | 名称 | 纹理目录 |
|---|---|---|
| 0 | `M4A4` | `models\weapons\Olezen\m4a4\` |
| 1 | `5` | 同上 |
| 2 | `m4a4_sil` | 同上 |

- 皮肤家族为 `[0, 1, 2]`，即 mesh 的材质索引直接对应上述纹理。
- mesh 使用情况（按 bodypart/model 解析）：
  - `v_rif_m4a1_v_m4a1_model.smd`：材质 0（主枪体）
  - `bullet01..04.smd`：材质 1（弹壳对象）
  - `m4a4_silencer.smd`：材质 2（silencer 网格）
  - `clamped1`/`clamped2`：材质 0
- 结论：`m4a4` 与 `5` 并非无用引用，分别被主枪体和多个网格实际使用。

## 二、官方资源缺口

- 官方 VPK 只有 `materials/models/weapons/Olezen/m4a4/m4a4_sil.{vmt,d,exp,n}` 四个文件；不存在 `Olezen/m4a4/m4a4.vmt` 或 `5.vmt`。
- 旧 `materials/models/weapons/v_models/rif_m4a1/rif_m4a1.vmt` 为 452 字节的有效 VMT；`materials/models/weapons/customization/rif_m4a1/rif_m4a1.vmt` 为 1,085 字节的有效 patch。0 字节的是 `customization/rif_m4a1/rif_m4a1_decal_*.vmt` 等贴花 VMT；报告 122 中“旧 VMT 为 0 字节”的说法已纠正。
- 报告 121 的 `extra-pak/csgo/custom/olezenfix/` 只覆盖了 `m4a4_sil`，因此主枪体和弹壳仍打印 not found。

## 三、本轮覆盖

- 在 `work/fullbuild/csgo_legacy/extra-pak/csgo/custom/olezenfix/materials/models/weapons/olezen/m4a4/` 新增：
  - `m4a4.vmt`（625 字节）
  - `5.vmt`（625 字节）
- 两份文件是官方 `m4a4_sil.vmt` 的逐字节复制（SHA-256 `68230c4c8b010f23af69cc8b590557810681c5b1735252f252efbeb222fb8ce0`），指向同一套官方 M4A4 atlas。
- 这是**可选实验性别名**：用唯一存在的官方 M4A4 atlas 填充缺失槽位，已有资源均来自官方，但该方法不是官方 2023 行为/映射的验证结论，也未做视觉一致性确认；不需要时可删除 `m4a4.vmt`/`5.vmt` 或整个 `olezenfix`。
- 已同步到测试运行 `csgo/custom/olezenfix/...`。

## 四、验证

`de_dust2` 40 秒冒烟（新 `stdshader_dx9.dll` 保留）：

- 日志 `work\x64test\olezenfix\console_after_aliases_20261215.log`，38,394 字节/727 行；
- `models/weapons/olezen/m4a4/m4a4` not found **0**（原 1）
- `models/weapons/olezen/m4a4/5` not found **0**（原 1）
- `models/weapons/olezen/m4a4/m4a4_sil` not found **0**
- `Original material not found` 0（本次运行未触发涂装路径，不能据此认为 C11 已修复）
- `Invalid blend mode` 0、`Engine Error` 0、`Host_NewGame` 2、`de_dust2` 8、`PNG load error` 0
- 验证后无残留 `csgo_win64`/`srcds_x64` 进程；官方 VPK、官方 DLL、`vmtcache.txt` 均未改。

## 五、剩余问题

- C9 根因仍是预编译 `vpklib.lib` 对相对路径/目录/文件名强制小写，纯别名覆盖不能解决混合大小写 VPK 读取；真正修复仍需重编/替换 `vpklib.lib`，受 `src/lib` 保护规则限制。
- C11 M4A4 自定义涂装基名映射未修：官方 `weapon_m4a1` 的 `paint_data` 仍是 `Name rif_m4a1`，2023 模型材质却是 `M4A4`/`5`/`m4a4_sil`；2019 `econ_item_view.cpp` 的基名匹配仍会打印 `Original material not found! Name: rif_m4a1`，需对照官方 2023 引擎的模型材质映射或谨慎实现别名匹配。
- 目标“23版x64全面补齐”尚未完成，保持 active。

## 六、产物

- `work\fullbuild\csgo_legacy\extra-pak\csgo\custom\olezenfix\materials\models\weapons\olezen\m4a4\{m4a4,5,m4a4_sil}.vmt`
- `work\x64test\olezenfix\console_after_aliases_20261215.log`
- `work\x64test\olezenfix\console_before_aliases_20261215_190659.log`
- `work\fullbuild\csgo_legacy\extra-pak\csgo\custom\olezenfix\PROVENANCE.txt`
