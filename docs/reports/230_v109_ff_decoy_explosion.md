# 230 · V109：`ff_damage_decoy_explosion` 默认关闭诱饵爆炸队友伤害

- 日期：2026-12-16
- 关联：报告 229（V108）
- 状态：**新增 `ff_damage_decoy_explosion`（默认 0，RELEASE|REPLICATED）；队友被 `decoy_projectile` 爆炸伤害时默认归零。**

## 依据与改动

- 2023 cvar 表：`ff_damage_decoy_explosion` 默认 `0`、flags `0x82000`（RELEASE|REPLICATED），help “Enables or disables team damage from decoy detonation”；
- `cs_player_shared.cpp` 新增该 cvar；
- `cs_player.cpp` `CCSPlayer::OnTakeDamage` 的队友伤害分支：当 cvar 为 false 且 `pInflictor` classname 为 `decoy_projectile` 时，将友好伤害缩放设为 `0`。

补丁：`work\src_backfill\v109_v4_ff_decoy_explosion.patch`。

## 验证

- v143 server/client_panorama 构建均 `MSBUILD_EXIT=0`。
- 新 `server.dll`：13,187,072 字节，SHA-256
  `57b92c10a054ec3721dafe94311d9637b164093d39ba8f93a8357ad4696f4cdd`；
- 新 `client_panorama.dll`：24,855,040 字节，SHA-256
  `d51c61c4ec55b36c6bf6b6b5d0482eb1227fb0133af386ad70bc60e09edf48b0`。
- 专用服务器 RCON `find ff_damage_decoy_explosion` 显示 `= "0" game replicated` 及 2023 help 文本。

## 边界

- 未在实际诱饵爆炸中验证队友伤害归零；
- 目前按 `pInflictor` classname `decoy_projectile` 判断，未做更多诱饵伤害来源区分。
