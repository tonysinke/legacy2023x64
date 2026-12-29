# 215 · V94：`sv_dz_parachute_reuse` 与落地后补回降落伞

- 日期：2026-12-16
- 关联：报告 204–214（Danger Zone 行为补充）
- 状态：**按 2023 `CCSPlayer::UpdateParachuteState` 分支新增 `sv_dz_parachute_reuse`（默认 1）；落地销毁降落伞后若 cvar 为真立即 `GiveParachute()`。**

## 2023 依据

- 2023 `server.dll` 包含 `sv_dz_parachute_reuse`，默认 `"1"`，flags `0x82000`（REPLICATED|RELEASE），help 为空；
- `CCSPlayer::UpdateParachuteState`（`0x10468880`）在落地销毁分支调用 `DeleteParachute`
  后检查该 cvar，非零则调用 `GiveParachute`（`0x10468730`）；
- 官方 client 二进制不含该 cvar 字符串，与本次 server-only 定义一致。

## 改动

`cs_player.cpp`：

- 生存模式 cvar 区新增：
  `ConVar sv_dz_parachute_reuse( "sv_dz_parachute_reuse", "1", FCVAR_REPLICATED | FCVAR_RELEASE, "" );`
- `UpdateParachuteState` 的 `PLAYER_PARACHUTE_LANDED` 超时分支：
  `DeleteParachute();`
  `if ( sv_dz_parachute_reuse.GetBool() ) GiveParachute();`

补丁：`work\src_backfill\v94_v4_parachute_reuse.patch`。

## 验证

- v143 server 构建：`MSBUILD_EXIT=0`，0 error。
- 新 `server.dll`：13,168,128 字节，SHA-256
  `c7073423756c0476143d155d571200d9a57976b3adada15c175256ca39a17e34`。
- 本地 `de_dust2` 40 秒存活；`Host_NewGame`=2、`Engine Error`=0、`Unable to localize`=0；
  `PrecacheScriptSound`=3、`Failed to load models`=2、`multiply defined`=1、
  `Too many proxies`=0。

## 边界

- 未做实际 Danger Zone 落地后补回降落伞的运行时验证。
