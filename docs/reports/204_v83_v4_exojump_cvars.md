# 204 · V83：补齐 2023 ExoJump cvars

- 日期：2026-12-16
- 关联：报告 192（V72 exojump 备份字段）
- 状态：**已补 5 个 2023 ExoJump cvars（默认值/帮助/flags 来自 2023 server.dll）；尚未接入跳跃/落地伤害/音效逻辑。**

## 2023 证据

从 2023 `server.dll` cvar 构造点提取：

| cvar | default | flags | help |
|---|---|---|---|
| `sv_jump_impulse_exojump_multiplier` | `1.05` | `0x82000`（REPLICATED\|RELEASE） | ExoJump impulse multiplier |
| `sv_falldamage_exojump_multiplier` | `0.4` | same | ExoJump fall damage multiplier |
| `sv_exojump_jumpbonus_up` | `0.58` | same | ExoJump upwards bonus when holding the jump button |
| `sv_exojump_jumpbonus_forward` | `0.4` | same | ExoJump forwards velocity bonus when duck jumping |
| `sv_exojump_soundramp` | `20.0` | `0x2000`（REPLICATED） | 空 |

官方 2023 server/client 还含 `m_flLastExoJumpTime` 网络字段；当前源码尚未实现该 runtime 字段及 ExoJump 跳跃效果。

## 改动

`cs_player.cpp` 在生存模式 cvar 区新增上述 5 个 `ConVar` 定义。

补丁：`work\src_backfill\v83_v4_exojump_cvars.patch`。

## 验证

- v143 server 构建：`MSBUILD_EXIT=0`，0 error。
- 新 `server.dll`：13,161,472 字节，SHA-256
  `c18c274e5e48f5314c0b8905ec89a46634525dd1a2e0fb00516d5828cdf0bacb`。
- 本地 `de_dust2` 40 秒存活；`Host_NewGame`=2、`Engine Error`=0、`Unable to localize`=0；
  `PrecacheScriptSound`=3、`Failed to load models`=2、`multiply defined`=1、
  `Too many proxies`=0。

## 边界

- 仅注册 cvar，未接线 ExoJump 逻辑；未添加 `m_flLastExoJumpTime` 网络字段。
