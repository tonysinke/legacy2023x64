# 209 · V88：补 ExoJump UI/生存提示 fallback tokens

- 日期：2026-12-16
- 关联：报告 204–207（ExoJump cvars/网络字段/落地伤害）
- 状态：**客户端 fallback 表补 8 个 2023 ExoJump 相关 token（文本取自本地官方中文资源）；仍未实现 exojump 升级实体/拾取/跳跃 UI。**

## 改动

`clientmode_csnormal.cpp` 的 `EnsureSurvivalHUDFallbackTokens` 增加：

- `SFUI_AlreadyHaveExoJump`
- `SFUI_ExoJumpEquipped`
- `SFUIHUD_InfoPanel_EquippingExoJump_Other`
- `SFUIHUD_InfoPanel_EquippingExoJump`
- `SFUIHUD_InfoPanel_Spec_EquippingExoJump`
- `CSGO_Item_Desc_Survival_Exojump`
- `CSGO_SrvlSpawnEquipAlert_spawn_equip_exojump`
- `Survival_SpawnEquip_exojump`

文本与本地 `links\legacy_install\csgo\resource` 的 2023 资源一致，使用 `\uXXXX` 转义。

补丁：`work\src_backfill\v88_v4_exojump_tokens.patch`。

## 验证

- v143 client_panorama 构建：`MSBUILD_EXIT=0`，0 error。
- 新 `client_panorama.dll`：24,852,480 字节，SHA-256
  `c945be5058dcd5ddab9d3de77fed5ad3def9a2a88ea2d36cea6e663acebc5b51`。
- 本地 `de_dust2` 40 秒存活；`Host_NewGame`=2、`Engine Error`=0、`Unable to localize`=0；
  `PrecacheScriptSound`=3、`Failed to load models`=2、`multiply defined`=1、
  `Too many proxies`=0。

## 边界

- 仅补 fallback token；没有 exojump 升级实体、拾取流程或装备 UI，运行时不会触发这些字符串。
