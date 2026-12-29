# 207 · V86：ExoJump 落地伤害倍率

- 日期：2026-12-16
- 关联：报告 204/206（ExoJump cvars）、报告 205（`m_flLastExoJumpTime`）
- 状态：**已接入 `sv_falldamage_exojump_multiplier`：`m_bHasExoJump` 玩家在结算落地伤害时乘以该 cvar。跳跃/音效逻辑仍未实现。**

## 2023 依据

- 2023 `CMoveHelperServer::PlayerFallingDamage`（`0x102E0A10`）在完成下方玩家伤害分摊后，
  若 `CCSPlayer` 存在、`*(char*)(player+0x15F2) != 0` 且伤害值大于阈值，则执行
  `flFallDamage *= sv_falldamage_exojump_multiplier`；
- 当前源码用新增的 `m_bHasExoJump` 对应 2023 的该标志。

## 改动

`movehelper_server.cpp`：

- 增加 `extern ConVar sv_falldamage_exojump_multiplier;`
- 在 `sv_falldamage_to_below_player_ratio` 分摊块之后、ghost/parachute 逻辑之前：

```cpp
CCSPlayer *pCSPlayer = ToCSPlayer( m_pHost );
if ( pCSPlayer && pCSPlayer->m_bHasExoJump && flFallDamage > 0.0f )
{
    flFallDamage *= sv_falldamage_exojump_multiplier.GetFloat();
}
```

- 删除原先稍后才定义的重复 `pCSPlayer` 声明。

补丁：`work\src_backfill\v86_v4_exojump_falldamage.patch`。

## 验证

- v143 server 构建：`MSBUILD_EXIT=0`，0 error。
- 新 `server.dll`：13,161,984 字节，SHA-256
  `9c4fc50fe6b8d97741a2fe5d74fee92fee6d10406a13dc550ebb02a039bbeb04`。
- 本地 `de_dust2` 40 秒存活；`Host_NewGame`=2、`Engine Error`=0、`Unable to localize`=0；
  `PrecacheScriptSound`=3、`Failed to load models`=2、`multiply defined`=1、
  `Too many proxies`=0。

## 边界

- 仅接入落地伤害倍率；`m_bHasExoJump` 仍然主要来自备份 Load（尚无 exojump 升级实体/物品拾取路径）。
- 未做真实 ExoJump 落地伤害运行时验证；跳跃脉冲与 `sv_exojump_jumpbonus_*`/音效仍未接入。
