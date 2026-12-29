# 168 · V53 候选：V8 squad wipe payout 接线 + 2 个新增本地化 fallback

- 日期：2026-12-15
- 关联：报告 165（`sv_dz_squad_wipe_reward` cvar）、报告 167（Panorama localization fallback）
- 状态：**已实现 V8 squad wipe 现金奖励的基础发放逻辑（攻击者 `AddAccount(...,"squad_wipe")`），并补充 2 个 Panorama 缺失 token fallback；事件/通知仍未实现。**

## 一、V8 squad wipe payout

### 改动

修改 `shared\cstrike15\cs_gamerules_survival.cpp`：

- 新增 `CountSurvivalSquadMembers( CCSPlayer *pVictim )`：
  - 仅对 `m_nSurvivalTeam >= 0` 的玩家计数；
  - 统计所有同 `m_nSurvivalTeam` 的 T 方玩家（含已死亡成员），用于判断是否属于一个 >1 人的小队。
- 在 `CSurvivalGameRules::OnPlayerKilled` 的既有分支：

```cpp
if ( !bHasLiveTeammate && m_spawnStage == SPAWN_STAGE_NONE )
{
    pVictim->SetDeathFlags( pVictim->GetDeathFlags() | CS_DEATH_SQUAD_WIPE );

    if ( pAttacker && pAttacker != pVictim && pAttacker->IsAlive() &&
         pAttacker->GetTeamNumber() != pVictim->GetTeamNumber() &&
         CountSurvivalSquadMembers( pVictim ) > 1 )
    {
        int nReward = sv_dz_cash_bundle_size.GetInt() * sv_dz_squad_wipe_reward.GetInt();
        if ( nReward > 0 )
            pAttacker->AddAccount( nReward, true, "squad_wipe" );
    }
}
```

- 奖励系数使用 `ConVarRef` 读取：
  - `sv_dz_cash_bundle_size`（默认 50）；
  - `sv_dz_squad_wipe_reward`（报告 165 已回填，默认 2）。
- 补丁：`work\src_backfill\v53_squad_wipe_payout.patch`

### 证据与边界

- 2023 `OnPlayerKilled` 反编译中确认奖励公式与 `"squad_wipe"` token；但完整小队条件依赖
  `FUN_10561ca0` 等未完全映射的 helper。
- 本轮以“同 survival team 成员数 >1 + 无存活队友 + 正常阶段”作为保守触发条件；
  未实现 2023 的 `show_survival_respawn_status` 事件、`#Survival_SquadWipePayout`
  提示与降级通知。
- 未做 Danger Zone 小队全灭运行时验证；默认 cvar 为 2，行为对 DZ 生效。

## 二、额外本地化 fallback

复测 V53 首次启动时新增 2 条缺失 token：
`#GameUI_Stationary`（`MoveSpeedLabel`）和 `#GameUI_Fire`（`TestSpread` 后代）。

- 在 `panorama/localization/localize.cpp` 的 fallback 表新增：
  - `GameUI_Stationary` → `静止`
  - `GameUI_Fire` → `开火`
- 补丁：`work\src_backfill\v53_localization_extra_tokens.patch`
- V52 后 fallback 表覆盖 token 数由 26 增至 28。

## 三、构建与验证

- v143 server 构建：`SERVER_EXIT=0`，0 个 error；`cs_gamerules_survival.cpp` 重编。
  - 新 `server.dll`：13,146,112 字节，SHA-256
    `b663ac315b09bd07c943a19a35607a3e08e1389beccdcf10df0b44aa8642ff8f`。
  - 上一版 `server.dll`（`9f5b3ad2...`）已备份为
    `csgo\bin\x64\server.dll.bak_preV53SquadWipePayout_20261215`。
  - `"squad_wipe"` 字符串：旧=1 → 新=2（新增调用点字符串）。
- v143 panorama 构建：`PANORAMA_EXIT=0`，0 个 error。
  - 新 `panorama.dll`：SHA-256
    `6d42f50742f46e1c6f61e0a85b3e950a17b31f859f3bee44aeee5b1a18457713`。
  - 上一版 `panorama.dll`（`8695af3b...`）已备份为
    `bin\x64\panorama.dll.bak_preV53ExtraLocalization_20261215`。
- 本地 `de_dust2` 40 秒（最终 panorama + server）：
  - `Unable to localize`=0（首次加 2 token 前为 2；V52 前为 36）；
  - `Engine Error`=0、`Late precache`=0；
  - `Failed to load models` 保持 2、`PrecacheScriptSound` 保持 3；
  - `Original material not found`=0、`multiply defined`=1；
  - 白名单警告保持 13/13；未生成 csgo 崩溃事件。

## 四、边界

- squad wipe payout 是基础实现，未覆盖 2023 完整通知/事件与降级逻辑；触发条件为推断，需后续
  在 Danger Zone 中验证。
- 本地化 fallback 文本是内建中文兼容文本，非官方资源层数据；资源层未修改。
- 目标“23版x64源码层完全补齐，资源层尚不修改”仍未完成，保持 active。

## 五、产物

- `work\src_backfill\v53_squad_wipe_payout.patch`
- `work\src_backfill\cs_gamerules_survival.cpp.origV53`
- `work\src_backfill\v53_localization_extra_tokens.patch`
- `work\x64test\v53_squad_wipe_payout\server.dll`、`server.pdb`、`server_build.log`
- `work\x64test\v53_squad_wipe_payout\panorama.dll`、`panorama_build.log`
- `work\x64test\v53_squad_wipe_payout\client_console_v53_local_20261215.log`
- `work\x64test\v53_squad_wipe_payout\client_console_v53_pano_20261215.log`
- `work\x64test\v53_squad_wipe_payout\v53_squad_wipe_payout_evidence.txt`
