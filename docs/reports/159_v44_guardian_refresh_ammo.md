# 159 · V44 候选：`sv_guardian_refresh_ammo_for_items_on_waves` 每波补弹

- 日期：2026-12-15
- 关联：报告 154（V39 注册该 cvar）
- 状态：**已在 `CheckRespawnWaves` 的波次开始处接入该 cvar：按逗号分隔的武器 classname，为玩家匹配的武器补满主/副弹药。默认空字符串保持原行为。**

## 一、候选与证据

- 2023 初始化数据（已由 V39 注册）：
  - 默认值 `""`，flags `FCVAR_RELEASE`；
  - 帮助 `"List of additional weapons to refill ammo on waves."`。
- 当前 `CCSGameRules::CheckRespawnWaves()` 在玩家重生后、chatter 前有明确的波次开始区域
  （`bGuardianWaveStarted`）。
- 当前弹药 API 已有现成模式：
  - `GetAmmoDef()->MaxCarry(ammoIndex, pPlayer)`；
  - `pPlayer->GetAmmoCount(ammoIndex)`；
  - `pPlayer->GiveAmmo(amount, GetAmmoDef()->GetAmmoOfIndex(ammoIndex)->pName)`。
- 2023 server 中该 cvar 只查到初始化/析构引用；行为按帮助文本推断。

## 二、改动

修改 `shared\cstrike15\cs_gamerules.cpp`，在 `CheckRespawnWaves` 重生循环之后、chatter 之前：

```cpp
if ( bGuardianWaveStarted && sv_guardian_refresh_ammo_for_items_on_waves.GetString()[0] )
{
    CUtlVector< char* > vecWeaponNames;
    V_SplitString( sv_guardian_refresh_ammo_for_items_on_waves.GetString(), ",", vecWeaponNames );
    // trim entries...

    for ( int i = 1; i <= MAX_PLAYERS; ++i )
    {
        CCSPlayer *pPlayer = ToCSPlayer( UTIL_PlayerByIndex( i ) );
        if ( !pPlayer || !pPlayer->IsAlive() )
            continue;

        for ( int w = 0; w < MAX_WEAPONS; ++w )
        {
            CBaseCombatWeapon *pWeapon = pPlayer->GetWeapon( w );
            if ( !pWeapon || !FClassnameIs( pWeapon, /* one of vecWeaponNames */ ) )
                continue;

            // primary ammo: top up to GetAmmoDef()->MaxCarry(ammoIndex, pPlayer)
            // secondary ammo (if UsesSecondaryAmmo && HasSecondaryAmmo): same
        }
    }
    vecWeaponNames.PurgeAndDeleteElements();
}
```

补丁：`work\src_backfill\v44_guardian_refresh_ammo.patch`

## 三、构建与验证

- v143 server 构建成功：`SERVER_EXIT=0`，0 个 error；`cs_gamerules.cpp` 重编。
- 新 `server.dll`：13,144,576 字节，SHA-256
  `47c5d9c68809ecef3262cb59a6153f3f8b918fbc6e2b12e3af48131529fbc1e0`。
- 上一版 `server.dll`（`afa878f4...`，13,143,552 字节）已备份为
  `csgo\bin\x64\server.dll.bak_preV44GuardianRefreshAmmo_20261215`。
- DLL 字符串计数：cvar 名与帮助文本旧/新均为 1（本轮仅接入行为）。
- 白名单缺失 cvar 警告保持 13 条 / 13 唯一。
- 本地 `de_dust2` 配合 `+sv_guardian_refresh_ammo_for_items_on_waves weapon_ak47`
  运行 40 秒存活；`Engine Error`=0、`Late precache`=0；
  `Failed to load models` 保持 2；`PrecacheScriptSound` 保持 3；无 csgo 崩溃事件。

## 四、边界

- 未在真实 Guardian/Coop 波次中验证 `weapon_ak47` 的备用弹药确实被补满；
  当前仅验证 cvar 加载、代码路径与进图稳定性。
- 2023 server 中该 cvar 未见直接游戏逻辑引用，行为依据帮助文本实现。
- 本轮仅对匹配 classname 的已持有武器补弹，不生成新武器；主/副弹药均按
  `MaxCarry` 上限补足。
- 官方安装、VPK、`vmtcache.txt` 未改；无残留游戏进程。
- 目标“23版x64源码层补齐”仍未完成，保持 active。

## 五、产物

- `work\src_backfill\v44_guardian_refresh_ammo.patch`
- `work\src_backfill\cs_gamerules.cpp.origV44`
- `work\x64test\v44_guardian_refresh_ammo\server.dll`、`server.pdb`、`server_build.log`
- `work\x64test\v44_guardian_refresh_ammo\client_console_v44_local_20261215.log`
- `work\x64test\v44_guardian_refresh_ammo\v44_guardian_refresh_ammo_evidence.txt`
