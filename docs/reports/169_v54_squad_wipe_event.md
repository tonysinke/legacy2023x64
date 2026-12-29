# 169 · V54 候选：V8 squad wipe 通知事件 + survival 本地化 token

- 日期：2026-12-15
- 关联：报告 165（`sv_dz_squad_wipe_reward`）、报告 168（squad wipe payout）
- 状态：**已加入 V8 `show_survival_respawn_status` 事件创建/触发（`loc_token=#Survival_SquadWipe`、攻击者 userid、duration=4），并给 3 个 survival 通知 token 加入 Panorama fallback；完整通知/升级/降级 UI 仍未实现。**

## 一、改动

### 1. Server 事件

在 `shared\cstrike15\cs_gamerules_survival.cpp` 的 squad wipe payout 分支中，`AddAccount` 后新增：

```cpp
IGameEvent *pSquadWipeEvent = gameeventmanager->CreateEvent( "show_survival_respawn_status" );
if ( pSquadWipeEvent )
{
    pSquadWipeEvent->SetString( "loc_token", "#Survival_SquadWipe" );
    pSquadWipeEvent->SetInt( "userid", pAttacker->GetUserID() );
    pSquadWipeEvent->SetInt( "duration", 4 );
    gameeventmanager->FireEvent( pSquadWipeEvent );
}
```

- 事件名来自 2023 `OnPlayerKilled` 反编译（`show_survival_respawn_status`），
  其 `loc_token`/`userid`/`duration` 字段与 2023 调用一致；
- `userid` 使用攻击者的 `GetUserID()`；
- 官方 VPK 目录中可找到 `show_survival_respawn_status` 字符串，推测事件已在资源中注册；
- 未添加 `#Survival_SquadWipePayout` 的 server `ClientPrint`，也未实现 2023 的降级循环通知。

补丁：`work\src_backfill\v54_squad_wipe_event.patch`

### 2. Panorama fallback token

在 `panorama/localization/localize.cpp` 的 fallback 表新增：

| token | 中文 fallback |
| --- | --- |
| `Survival_SquadWipe` | `小队已被消灭` |
| `Survival_Respawn_Unavailable` | `无法重生` |
| `Survival_SquadWipePayout` | `小队全灭奖励：` |

- fallback token 总数：28（V53）→ 31（V54）。
- 资源层未修改。

补丁：`work\src_backfill\v54_survival_localization_tokens.patch`

## 二、构建与验证

- v143 server 构建：`SERVER_EXIT=0`，0 个 error。
  - 新 `server.dll`：13,146,112 字节，SHA-256
    `c7b8a1e2a72ead1b0e4b427b4533880ef34c8b58bd38b793475de9495944a46b`。
  - 上一版 `server.dll`（`b663ac31...`）已备份为
    `csgo\bin\x64\server.dll.bak_preV54SquadWipeEvent_20261215`。
  - 新 DLL 含 `show_survival_respawn_status`=1、`#Survival_SquadWipe`=1。
- v143 panorama 构建：`PANORAMA_EXIT=0`，0 个 error。
  - 新 `panorama.dll`：SHA-256
    `ee7e2095d805cc7e164e8993e89dbcecbb684fed2dcb2989e3a37a425708c33e`。
  - 上一版 `panorama.dll`（`6d42f507...`）已备份为
    `bin\x64\panorama.dll.bak_preV54SquadWipeTokens_20261215`。
- 本地 `de_dust2` 40 秒：
  - `Unable to localize`=0；
  - `Engine Error`=0、`Late precache`=0；
  - `Failed to load models` 保持 2、`PrecacheScriptSound` 保持 3；
  - `Original material not found`=0、`multiply defined`=1；
  - 白名单警告保持 13/13；未生成 csgo 崩溃事件。

## 三、边界

- 未实际进入 Danger Zone 并触发 squad wipe，因此事件是否在 2019 客户端正确显示
  `#Survival_SquadWipe` 尚未运行时确认；只验证了编译、字符串和启动回归。
- 未实现 `#Survival_SquadWipePayout` 的 server 侧文字提示（2023 `FUN_103ca6e0`），
  也未实现降级 `show_survival_respawn_status`（`#Survival_Respawn_Unavailable`）通知。
- 资源层未修改；fallback token 内建在 Panorama 源码中。
- 目标“23版x64源码层完全补齐，资源层尚不修改”仍未完成，保持 active。

## 四、产物

- `work\src_backfill\v54_squad_wipe_event.patch`
- `work\src_backfill\cs_gamerules_survival.cpp.origV54`
- `work\src_backfill\v54_survival_localization_tokens.patch`
- `work\src_backfill\panorama_localize.cpp.origV54`
- `work\x64test\v54_squad_wipe_event\server.dll`、`server_build.log`
- `work\x64test\v54_squad_wipe_event\panorama.dll`、`panorama_build.log`
- `work\x64test\v54_squad_wipe_event\client_console_v54_local_20261215.log`
- `work\x64test\v54_squad_wipe_event\v54_squad_wipe_event_evidence.txt`
