# 238 · V117：`nav_approach_points_area_size_threshold` 接入

- 日期：2026-12-16
- 关联：报告 237（V116）
- 状态：**`CCSNavArea::ComputeApproachAreas` 的硬编码 200 最小面积改为读取 2023 cvar `nav_approach_points_area_size_threshold`。**

## 依据与改动

- V116 已注册 `nav_approach_points_area_size_threshold`（默认 200，flags 0，2023 help：
  “Ignore nav areas with at least one side smaller than this amount during approach point calculation.”）；
- `cs_nav_generate.cpp` 中 `ComputeApproachAreas` 原实现硬编码
  `const float minSize = 200.0f;`；
- 新增 `extern ConVar nav_approach_points_area_size_threshold;`，并改为
  `nav_approach_points_area_size_threshold.GetFloat()`。

补丁：`work\src_backfill\v117_v4_nav_approach_threshold.patch`。

## 验证

- v143 server/client_panorama 构建均 `MSBUILD_EXIT=0`。
- 新 `server.dll`：13,196,800 字节，SHA-256
  `91f3b0794529249d7d3a6abc5526ab115027c1782908f7b80d8029026cf3ee33`；
- 新 `client_panorama.dll`：24,862,208 字节，SHA-256
  `392114899c351e8f389925192decacc44861d42f4836edb28a9191fcd6a3b714`。

## 边界

- 未重新生成/验证实际 nav mesh 的 approach area 输出；
- 期间尝试启用 `CS_SHIELD_ENABLED` 因旧盾代码缺少 `CanBeUsedWithShield/GetShieldViewModel` 等原因失败，已回滚宏并通过重建 PCH 恢复正常构建。
