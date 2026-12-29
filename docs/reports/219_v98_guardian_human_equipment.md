# 219 · V98：Guardian 人类玩家额外起始装备 cvar

- 日期：2026-12-16
- 关联：报告 143/158/159（Guardian 装备 cvars）
- 状态：**新增 `sv_guardian_starting_equipment_humans`（2023 默认空串，`FCVAR_RELEASE`）；Guardian Spawn 时仅对非 bot 玩家解析并发放该逗号分隔装备列表。**

## 2023 依据

- 2023 `server.dll` 中该 cvar：default `""`，flags `0x80000`（`FCVAR_RELEASE`），
  help “Extra starting equipment for human players in guardian modes”；
- 未在 server 代码中找到对该 cvar 的额外直接引用（可能由脚本/配置使用）；本轮按 help 语义接入人类玩家起始装备。

## 改动

`cs_player.cpp`：

- 新增 cvar：
  `ConVar sv_guardian_starting_equipment_humans( "sv_guardian_starting_equipment_humans", "", FCVAR_RELEASE, "Extra starting equipment for human players in guardian modes" );`
- `CCSPlayer::Spawn` 在 `IsPlayingCoopGuardian() && !IsBot()` 时解析该逗号分隔列表并
  `GiveNamedItem`。

补丁：`work\src_backfill\v98_v4_guardian_human_equipment.patch`。

## 验证

- v143 server 构建：`MSBUILD_EXIT=0`，0 error。
- 新 `server.dll`：13,170,176 字节，SHA-256
  `0cd2722c8b113739c36f853eca8a12fa2a442965c4fae06c189bbd3981c6455d`。
- 本地 `de_dust2` 40 秒存活；`Host_NewGame`=2、`Engine Error`=0、`Unable to localize`=0；
  `PrecacheScriptSound`=3、`Failed to load models`=2、`multiply defined`=1、
  `Too many proxies`=0。

## 边界

- 2023 二进制未发现该 cvar 的直接代码引用；本轮按 cvar help 语义接入，可能与 2023 脚本侧使用方式不同；
- 未做 Guardian 模式下的运行时装备验证。
