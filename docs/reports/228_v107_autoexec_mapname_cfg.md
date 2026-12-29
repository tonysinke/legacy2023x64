# 228 · V107：`sv_autoexec_mapname_cfg` 与自定义模式地图 cfg 门控

- 日期：2026-12-16
- 关联：报告 227（V106）
- 状态：**新增 2023 `sv_autoexec_mapname_cfg`（默认 0，RELEASE），自定义模式仅在开启时自动执行 `maps/cfg/<map>.cfg`。**

## 依据与改动

- 2023 cvar 表：`sv_autoexec_mapname_cfg` 默认 `0`、flags `0x80000`（RELEASE），help “Execute a mapname cfg file on the server automatically in custom game modes that require it.”；
- `cs_gamerules.cpp` 的自定义模式地图 cfg 执行分支原来无条件执行；
- 新增 cvar，并在 `IsPlayingCustomGametype()` 分支前增加 `sv_autoexec_mapname_cfg.GetBool()` 条件。

补丁：`work\src_backfill\v107_v4_autoexec_mapname_cfg.patch`。

## 验证

- v143 server/client_panorama 构建均 `MSBUILD_EXIT=0`。
- 新 `server.dll`：13,186,048 字节，SHA-256
  `803b85f3425fde33789ece14b2ac5db62b09b90881e148a8676e82c3f4d39cdb`；
- 新 `client_panorama.dll`：24,854,528 字节，SHA-256
  `4257dd21a5b962a4579464d98bd31520269905653c5c0b9d46d27db5e1e33c8e`。
- 专用服务器 RCON `find sv_autoexec_mapname_cfg` 显示 `= "0" game` 及完整 help 文本。

## 边界

- 未在自定义游戏模式中实际验证地图 cfg 的执行/不执行路径。
