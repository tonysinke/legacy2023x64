# 206 · V85：ExoJump cvars 移入共享移动代码

- 日期：2026-12-16
- 关联：报告 204（V83 只注册在 server）
- 状态：**官方 2023 client 也包含这些 ExoJump cvar 字符串；将 5 个 cvar 定义从 server `cs_player.cpp` 移至共享 `cs_gamemovement.cpp`（与 `sv_jump_impulse` 同文件），使 server/client 均注册。ExoJump 逻辑仍未接线。**

## 改动

- `cs_player.cpp`：移除 V83 新增的 5 个 ExoJump `ConVar` 定义；
- `cs_gamemovement.cpp`：在 `sv_jump_impulse` 后新增同样的 5 个定义（默认/help/flags 保持 V83 的 2023 值）。

补丁：`work\src_backfill\v85_v4_exojump_cvars_shared.patch`。

## 验证

- v143 server/client_panorama 构建均 `MSBUILD_EXIT=0`。
- 新 `server.dll`：13,161,984 字节，SHA-256
  `da6d445d34feae3c6ce32b32847754807fd0639f4390155a0989b66254f6b154`；
- 新 `client_panorama.dll`：24,851,968 字节，SHA-256
  `61cc56c649bdf205953905f08e462037acb9ee8325b8b3d8e177002d367b9f2a`。
- 本地 `de_dust2` 40 秒存活；`Host_NewGame`=2、`Engine Error`=0、`Unable to localize`=0；
  `PrecacheScriptSound`=3、`Failed to load models`=2、`multiply defined`=1、
  `Too many proxies`=0。

## 边界

- 仅将 cvar 定义放到共享文件；未实现 `CheckJumpButton`/落地伤害/音效逻辑。
