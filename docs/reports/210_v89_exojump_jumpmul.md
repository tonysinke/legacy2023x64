# 210 · V89：ExoJump 跳跃脉冲倍率

- 日期：2026-12-16
- 关联：报告 204–207（ExoJump cvars/网络字段/落地伤害）
- 状态：**ExoJump 玩家在共享 `CheckJumpButton` 中按 `sv_jump_impulse_exojump_multiplier` 放大跳跃脉冲，并更新 `m_flLastExoJumpTime`；server/client 均生效。**

## 实现

- `cs_gamemovement.cpp`：`CheckJumpButton` 计算 `flJumpImpulse`：
  - `bExoJump = m_pCSPlayer->HasExoJump()`；
  - 若为 true，`flJumpImpulse *= sv_jump_impulse_exojump_multiplier`；
  - 蹲跳/普通跳分支均使用该值；
  - 起跳后写 `m_pCSPlayer->m_flLastExoJumpTime = gpGlobals->curtime`。
- `cs_player.h`：server `HasExoJump()` 返回 `m_bHasExoJump`；
- `c_cs_player.h`：client `HasExoJump()` 返回网络字段 `m_flLastExoJumpTime > 0.0f`；
- `cs_gamerules.cpp` Load：`exojump` 为 true 时同时把 `m_flLastExoJumpTime` 设为 `gpGlobals->curtime`，false 时清零，使 client 能通过已有网络字段得知 ExoJump 状态。

补丁：`work\src_backfill\v89_v4_exojump_jumpmul.patch`。

## 验证

- v143 server/client_panorama 构建均 `MSBUILD_EXIT=0`。
- 新 `server.dll`：13,161,984 字节，SHA-256
  `4522ccf12b353f54aaa9ca9d7833a26f81ec572c4a1dbdf941cf796808a82166`；
- 新 `client_panorama.dll`：24,852,480 字节，SHA-256
  `6649772d1fbbe407ec1232da7984f1d3da2961af47d036530697779ad3a31904`。
- 本地 `de_dust2` 40 秒存活；`Host_NewGame`=2、`Engine Error`=0、`Unable to localize`=0；
  `PrecacheScriptSound`=3、`Failed to load models`=2、`multiply defined`=1、
  `Too many proxies`=0。

## 边界

- 只接入 `jump impulse` 倍率和状态同步；`sv_exojump_jumpbonus_forward/up`、音效 ramp 仍未接入。
- 尚未实现 exojump 升级实体/拾取路径；当前 ExoJump 状态主要来自 backup Load。
- 未做实际跳跃/预测运行时验证。
