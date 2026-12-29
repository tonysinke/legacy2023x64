# 171 · V56 候选：V8 ArmsRace 降级通知事件

- 日期：2026-12-15
- 关联：报告 169（squad wipe 通知事件）、报告 170（payout 文字提示）
- 状态：**已在 `CCSPlayer::UpdateTeamLeaderPlaySound` 的 `UI.ArmsRace.Demoted` 处补发 `show_survival_respawn_status` 事件（`loc_token=#Survival_Respawn_Unavailable`、userid、duration=3）；未做 ArmsRace 运行时验证。**

## 一、改动

修改 `server\cstrike15\cs_player.cpp` 的 `CCSPlayer::UpdateTeamLeaderPlaySound`：

```cpp
CSingleUserRecipientFilter filter( pPlayer );
EmitSound( filter, pPlayer->entindex(), "UI.ArmsRace.Demoted" );
IGameEvent *pDemotedEvent = gameeventmanager->CreateEvent( "show_survival_respawn_status" );
if ( pDemotedEvent )
{
    pDemotedEvent->SetString( "loc_token", "#Survival_Respawn_Unavailable" );
    pDemotedEvent->SetInt( "userid", pPlayer->GetUserID() );
    pDemotedEvent->SetInt( "duration", 3 );
    gameeventmanager->FireEvent( pDemotedEvent );
}
```

- 与 2023 `OnPlayerKilled` 降级通知的 `show_survival_respawn_status` 字段一致；
- 使用已有 Panorama / HUD fallback token `Survival_Respawn_Unavailable`；
- 补丁：`work\src_backfill\v56_survival_demotion_event.patch`

## 二、构建与验证

- v143 server 构建：`SERVER_EXIT=0`，0 个 error；`cs_player.cpp` 重编。
- 新 `server.dll`：13,146,624 字节，SHA-256
  `57ac0fc52bc8d0b54f5077413f2f9ca3e3f9a8335a65440dc6e1419405fd3c82`。
- 上一版 `server.dll`（V55 `1eaad5f5...`）已备份为
  `csgo\bin\x64\server.dll.bak_preV56SurvivalDemotionEvent_20261215`。
- `#Survival_Respawn_Unavailable` 字符串：V55 服务器 DLL 中 0 → 新 DLL 1。
- 本地 `de_dust2` 40 秒：
  - `Unable to localize`=0；
  - `Engine Error`=0、`Late precache`=0；
  - `Failed to load models` 保持 2、`PrecacheScriptSound` 保持 3；
  - `Original material not found`=0、`multiply defined`=1；
  - 白名单警告保持 13/13；未生成 csgo 崩溃事件。

## 三、边界

- 未实际进入 ArmsRace 触发 leader 变更，事件是否在客户端显示 `#Survival_Respawn_Unavailable`
  未运行时确认。
- 当前 `cs_gamerules.cpp` 的另一处 `UI.ArmsRace.Demoted`（回合胜负相关）未加入事件；
  本轮只改 `UpdateTeamLeaderPlaySound`。
- 未实现降级时的其它 2023 逻辑；资源层未修改。
- 目标“23版x64源码层完全补齐，资源层尚不修改”仍未完成，保持 active。

## 四、产物

- `work\src_backfill\v56_survival_demotion_event.patch`
- `work\src_backfill\cs_player.cpp.origV56`
- `work\x64test\v56_survival_demotion\server.dll`、`server_build.log`
- `work\x64test\v56_survival_demotion\client_console_v56_local_20261215.log`
- `work\x64test\v56_survival_demotion\v56_survival_demotion_evidence.txt`
