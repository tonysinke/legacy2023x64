# 246 · V125：`sv_fade_player_visibility_farz` 客户端可见性衰减

- 日期：2026-12-16
- 关联：报告 245（V124）
- 状态：**`C_CSPlayer::ShouldDraw` 在 cvar > 0 时按与本地玩家的距离隐藏/渐隐其他玩家。**

## 依据与改动

- 2023 cvar `sv_fade_player_visibility_farz`（默认 0，RELEASE|REPLICATED，无 help）此前只注册未使用；
- 在客户端 `c_cs_player.cpp` 的 `ShouldDraw` 末尾加入：
  - 距离 >= farz：不绘制；
  - farz*0.5 ~ farz：`kRenderTransTexture` + `RemapValClamped` alpha；
  - farz 为 0 时不改变行为。

补丁：`work\src_backfill\v125_v4_fade_visibility_farz.patch`。

## 验证

- v143 client_panorama 构建 `MSBUILD_EXIT=0`；server 未改，保持 V124。
- 新 `client_panorama.dll`：24,862,720 字节，SHA-256
  `04b06c7e4c40d97d55a5ed873cbeb16d929effe2c1019f4f18dfbe7fa7888618`。

## 边界

- 距离衰减语义为按 cvar 名称作的近似实现，未与 2023 客户端逐字节核对；
- 未在游戏中开启 cvar 验证渲染效果，也未处理 `ShouldDraw` 恢复 normal render mode 的细节。
