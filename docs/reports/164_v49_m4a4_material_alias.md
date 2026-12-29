# 164 · V49 候选：M4A4 自定义材质基名兼容回退

- 日期：2026-12-15
- 关联：报告 122/123（C11 M4A4 基名映射调查）
- 状态：**已在 `CEconItemView` 的两个自定义材质创建路径中增加 `rif_m4a1` → `M4A4` 材质名回退；M4A4 `paint_data` 的 `Name rif_m4a1` 可匹配 2023 模型的主体材质 `M4A4`。**

## 一、根因与证据

- 官方 `scripts/items/items_game.txt` 的 `weapon_m4a1_prefab` `paint_data`：
  - 只有 `PaintableMaterial0`，`Name` 为 `rif_m4a1`；
  - 没有 `OrigMat`/`FolderName` 等映射字段。
- 2023 `v_rif_m4a1.mdl` 材质槽位为：
  - `M4A4`（主枪体，槽位 0）；
  - `5`（子弹）；
  - `m4a4_sil`（消音器，槽位 2）。
- 当前 `econ_item_view.cpp` 的两个自定义材质创建路径通过
  `GetOriginalMaterialBaseName()` 与模型材质基名做 `V_stricmp`；
  `rif_m4a1` 与 `M4A4` 不相等，导致：
  - 打印 `Original material not found! Name: rif_m4a1`；
  - 自定义材质处理器不会被加入/创建。

## 二、改动

修改 `shared\econ\econ_item_view.cpp`：

```cpp
static bool IsLegacyM4A4PaintBaseName( const char *pBaseName )
{
    return pBaseName && !V_stricmp( pBaseName, "rif_m4a1" );
}
```

在两个找到 `Original material not found` 对应的材质查找循环中，在原
`if ( !bFound )` 判断**之前**增加回退：

```cpp
if ( !bFound && IsLegacyM4A4PaintBaseName( pVisualsDataProcessor->GetOriginalMaterialBaseName() ) )
{
    for ( nModelMaterialIndex = 0; nModelMaterialIndex < pStudioHdr->numtextures; nModelMaterialIndex++ )
    {
        mstudiotexture_t *pTexture = pStudioHdr->pTexture( nModelMaterialIndex );
        V_FileBase( pTexture->pszName(), szBaseName, sizeof( szBaseName ) );
        if ( !V_stricmp( szBaseName, "M4A4" ) )
        {
            bFound = true;
            break;
        }
    }
}
```

- 仅对 `paint_data` 基名 `rif_m4a1` 生效；
- 找到 `M4A4` 后继续进入原有 `else` 分支创建自定义材质；
- 其它武器/其它基名行为不变。

补丁：`work\src_backfill\v49_m4a4_material_alias.patch`

## 三、构建与验证

- v143 client_panorama 构建成功：`CLIENT_EXIT=0`，0 个 error；
  `econ_item_view.cpp` 重编。
- 新 `client_panorama.dll`：24,844,288 字节，SHA-256
  `9a01bcd613b3caaa2ca8db2b81c1e211f4f65eee84e6d479b0bc83699f14b79f`。
- 上一版 `client_panorama.dll`（`143bc9c8...`）已备份为
  `csgo\bin\x64\client_panorama.dll.bak_preV49M4A4Alias_20261215`。
- 本地 `de_dust2` 40 秒进图存活：
  - `Original material not found` 0；
  - `Engine Error` 0、`Late precache` 0；
  - `Failed to load models` 保持 2、`PrecacheScriptSound` 保持 3；
  - `multiply defined` 保持 V48 后的 1（剩余 `$phongboost`）；
  - 白名单警告保持 13/13；无 csgo 崩溃事件。

## 四、边界

- 本地 `de_dust2` 未触发 M4A4 自定义涂装/装备路径，因此未验证回退后是否真的
  生成并应用自定义材质；需要装备带涂装 M4A4 并检查材质/视觉。
- 本次只把主体材质 `rif_m4a1` 映射到 `M4A4`；未映射子弹槽 `5` 或消音器槽
  `m4a4_sil`。若自定义涂装需要覆盖这些槽位，仍待后续校准。
- 官方 2023 引擎的基名映射规则未直接反编译确认；本轮是基于 `paint_data` 与模型
  材质槽位做的兼容回退。
- 官方安装、VPK、`vmtcache.txt` 未改；无残留游戏进程。
- 目标“23版x64源码层完全补齐”仍未完成，保持 active。

## 五、产物

- `work\src_backfill\v49_m4a4_material_alias.patch`
- `work\src_backfill\econ_item_view.cpp.origV49`
- `work\x64test\v49_m4a4_material_alias\client_panorama.dll`、`client_build.log`
- `work\x64test\v49_m4a4_material_alias\client_console_v49_local_20261215.log`
- `work\x64test\v49_m4a4_material_alias\v49_m4a4_material_alias_evidence.txt`
