# 205 · V84：补 `m_flLastExoJumpTime` 网络字段

- 日期：2026-12-16
- 关联：报告 192（exojump 备份字段）、报告 204（ExoJump cvars）
- 状态：**按官方 2023 client/server 字符串补 `m_flLastExoJumpTime` 网络字段（server SendProp + client RecvProp）；跳跃/落地伤害/音效逻辑尚未接线。**

## 证据

- 官方 2023 `server.dll` / `client_panorama.dll` 均包含 `m_flLastExoJumpTime` 字符串（官方 2023 均有该网络字段）；
- 当前 2019 源码原无该字段；
- 官方 2023 `CheckJumpButton`（`0x103FB370`）会读取 `sv_jump_impulse_exojump_multiplier`、
  `sv_exojump_jumpbonus_*`、`sv_exojump_soundramp` 等 cvar，本轮尚未移植该分支。

## 改动

- `cs_player.h` / `c_cs_player.h`：增加 `CNetworkVar( float, m_flLastExoJumpTime );`；
- `cs_player.cpp`：构造清零；`SendPropFloat( SENDINFO( m_flLastExoJumpTime ) )`；
- `c_cs_player.cpp`：`RecvPropFloat( RECVINFO( m_flLastExoJumpTime ) )`。

补丁：`work\src_backfill\v84_v4_exojump_netfield.patch`。

## 验证

- v143 server/client_panorama 构建均 `MSBUILD_EXIT=0`。
- 新 `server.dll`：13,161,984 字节，SHA-256
  `c6b61254e7e6679ece09aabd1c61030d03183a21eb6b242fef85abd0c89167aa`；
- 新 `client_panorama.dll`：24,851,456 字节，SHA-256
  `90758bf96c85ec43c0c642a0cc7ac2d68835c226f8fda25ebe44a73db282b695`。
- 本地 `de_dust2` 40 秒存活；`Host_NewGame`=2、`Engine Error`=0、`Unable to localize`=0；
  `PrecacheScriptSound`=3、`Failed to load models`=2、`multiply defined`=1、
  `Too many proxies`=0。

## 边界

- 仅补网络字段，未实现 ExoJump 跳跃/落地/音效行为；未做运行时验证。
