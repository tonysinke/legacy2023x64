# 216 · V95：ExoJump 向上跳跃加成

- 日期：2026-12-16
- 关联：报告 204–214（ExoJump 行为）
- 状态：**`CheckJumpButton` 对 ExoJump 且垂直速度在 100~500 的玩家，按 `sv_gravity * sv_exojump_jumpbonus_up * frametime` 增加向上速度。**

## 2023 依据

- 2023 `CheckJumpButton` 的 ExoJump 分支在垂直速度处于
  `100.0 < v.z < 500.0` 时执行
  `v.z += sv_gravity * sv_exojump_jumpbonus_up * gpGlobals->frametime`；
- `sv_gravity` 对象为 800，`sv_exojump_jumpbonus_up` 默认 `0.58`。

## 改动

`cs_gamemovement.cpp`：

- 增加 `extern ConVar sv_gravity;`；
- 在 `CheckJumpButton` 末尾、置 `IN_JUMP` 前新增：

```cpp
if ( bExoJump && mv->m_vecVelocity[2] > 100.0f && mv->m_vecVelocity[2] < 500.0f )
{
    mv->m_vecVelocity[2] += sv_gravity.GetFloat() * sv_exojump_jumpbonus_up.GetFloat() * gpGlobals->frametime;
}
```

补丁：`work\src_backfill\v95_v4_exojump_upbonus.patch`。

## 验证

- v143 server/client_panorama 构建均 `MSBUILD_EXIT=0`。
- 新 `server.dll`：13,168,640 字节，SHA-256
  `65414dd87c67f7bc95b4a0b3565caf1de5b15198690d1229f454a630431d0faa`；
- 新 `client_panorama.dll`：24,854,528 字节，SHA-256
  `3c430814b36415805ea3b5fc80d649ec165a72ec377f01763a160b4e16f4378f`。
- 本地 `de_dust2` 40 秒存活；`Host_NewGame`=2、`Engine Error`=0、`Unable to localize`=0；
  `PrecacheScriptSound`=3、`Failed to load models`=2、`multiply defined`=1、
  `Too many proxies`=0。

## 边界

- 未复现 2023 的声音 ramp/音效句柄与 `sv_exojump_soundramp`；
- 未复现 `sv_exojump_jumpbonus_forward` 的向前速度加成和 2 秒计时条件；
- 未做实际 ExoJump 跳跃运行时验证。
