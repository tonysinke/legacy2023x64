# 225 · V104：`sv_dz_paradrop` 控制台命令

- 日期：2026-12-16
- 关联：报告 220–224（V4/V103 系列）
- 状态：**新增 `sv_dz_paradrop` 管理员命令与 `CSurvivalGameRules::ForceAutoDropParadrops()` 包装；命令注册与执行已验证，危险区实际投放路径未验证。**

## 依据与改动

- 2023 `server.dll` 中存在 `sv_dz_paradrop` 字符串，与现有 `sv_dz_reset_danger_zone` 相邻；
- `cs_gamerules_survival.cpp` 在 `sv_dz_reset_danger_zone` 后新增 `CON_COMMAND( sv_dz_paradrop, "" )`，
  `UTIL_IsCommandIssuedByServerAdmin()` 守卫后调用 `ForceAutoDropParadrops()`；
- `cs_gamerules_survival.h` 公共区新增 `ForceAutoDropParadrops()`，转发到既有私有 `AutoDropParadrops()`。

补丁：`work\src_backfill\v104_v4_paradrop_command.patch`。

## 验证

- v143 server/client_panorama 构建均 `MSBUILD_EXIT=0`。
- 新 `server.dll`：13,184,512 字节，SHA-256
  `3c507de5e69474b88d6061b2b61510435d8f311820d5035c6dc60d39782551a7`；
- 新 `client_panorama.dll`：24,854,528 字节，SHA-256
  `e6240fc3999af6948095101ebd8fe52f33552f43a837dc409e2a3efb3331d0ef`。
- 专用服务器 RCON：`find sv_dz_paradrop` 返回 `"sv_dz_paradrop" game` 命令；执行
  `sv_dz_paradrop` 后服务器存活、无崩溃。

## 边界

- 2023 二进制中该命令的确切回调行为未能反编译确认；本轮映射到既有 `AutoDropParadrops()`；
- 未在 Danger Zone 对局中验证实际投放效果。
