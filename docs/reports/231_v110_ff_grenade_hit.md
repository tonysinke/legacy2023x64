# 231 · V110：`ff_damage_grenade_hit` 投掷物碰撞队友伤害开关

- 日期：2026-12-16
- 关联：报告 230（V109）
- 状态：**新增 `ff_damage_grenade_hit`（默认 1，RELEASE|REPLICATED）；关闭时屏蔽投掷物碰撞（`DMG_CLUB`）造成且 inflictor classname 含 `grenade` 的队友伤害。**

## 依据与改动

- 2023 cvar 表：`ff_damage_grenade_hit` 默认 `1`、flags `0x82000`（RELEASE|REPLICATED），
  help “Enables or disables team damage from thrown grenade impacts”；
- `cs_player_shared.cpp` 新增该 cvar；
- `cs_player.cpp` `CCSPlayer::OnTakeDamage` 在队友伤害分类后：
  - 若 `DMG_CLUB` 且 `pInflictor` classname 含 `grenade`，并 `ff_damage_grenade_hit` 为 false，直接返回 0。

补丁：`work\src_backfill\v110_v4_ff_grenade_hit.patch`。

## 验证

- v143 server/client_panorama 构建均 `MSBUILD_EXIT=0`。
- 新 `server.dll`：13,187,072 字节，SHA-256
  `66b040570b6d8305783bba9a182133fcd3e149e55e842f7e0c1442ae7f708b54`；
- 新 `client_panorama.dll`：24,855,040 字节，SHA-256
  `e83aa0fc9bf6552ada070cc80d1c53826825e60517a18ce87f4c04f79d7cc8bb`。
- 专用服务器 RCON `find ff_damage_grenade_hit` 显示 `= "1" game replicated` 及 2023 help 文本。

## 边界

- 默认值为 1，默认行为不变；仅关闭时生效；
- 按 `DMG_CLUB` + inflictor classname 含 `grenade` 判定，未做实际投掷碰撞测试。
