# 237 · V116：剩余 2023 服务端 cvar 注册收尾

- 日期：2026-12-16
- 关联：报告 236（V115）
- 状态：**补齐 2023 `server.dll` cvar 初始化表中剩余的游戏源码 cvar；除由 bonesetup/vgui_controls 链接库提供的 2 个外，表中 cvar 名称已完成注册覆盖。**

## 改动

`cs_gamerules.cpp` 新增（按 2023 cvar 表默认值/flags/help）：

- `dev_break_after_count`、`sv_closecaption`、`mod_load_showstall`、
  `nav_approach_points_area_size_threshold`；
- `cv_bot_ai_bt_debug_target`、`cv_bot_ai_bt_moveto_show_next_hiding_spot`、`cv_bot_ai_bt_hiding_spot_show`；
- `cl_grenadepreview`、`cl_simdbones`、`BlendBonesMode`、`anim_3wayblend`、`anim_twistbones_enabled`。

补丁：`work\src_backfill\v116_v4_remaining_cvars.patch`。

## 验证

- v143 server/client_panorama 构建均 `MSBUILD_EXIT=0`。
- 临时加入 `cl_use_simd_bones`/`panel_test_title_safe` 时与 `bonesetup.lib`/`vgui_controls.lib`
  出现重复符号，因此这两个 cvar 确认由链接库提供，不加入游戏源码。
- 新 `server.dll`：13,196,800 字节，SHA-256
  `ddfd7a45e184a1300ff38e7f91235936dc39ae112adfe90105054d886b0f0811`；
- 新 `client_panorama.dll`：24,862,208 字节，SHA-256
  `71d3034ae4fc93d866e0e2e1e78d874b00970ef4e6c16e8c6bf85031efb276ed`。
- 专用服务器 RCON `find` 确认 `sv_closecaption = "1" game replicated`、
  `cl_grenadepreview = "0" game cheat`。

## 边界

- 本轮只做 cvar 注册/覆盖收尾；多数新增 cvar 仍无对应 2023 行为逻辑；
- `cl_use_simd_bones`、`panel_test_title_safe` 由链接库提供，未在游戏源码中重复定义。
