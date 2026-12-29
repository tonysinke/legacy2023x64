# 158 · V43 候选：`sv_guardian_extra_equipment_ct/t` 出生额外装备

- 日期：2026-12-15
- 关联：报告 154（V39 注册该组 cvar）
- 状态：**已在 `CCSPlayer::Spawn()` 的 Guardian 出生逻辑中接入两个 cvar：按队伍解析逗号分隔的 classname，并在 `BaseClass::Spawn()` 后发放。默认空字符串保持原行为。**

## 一、候选与证据

- 2023 初始化数据（已由 V39 注册）：
  - `sv_guardian_extra_equipment_ct`：默认 `""`，flags `FCVAR_RELEASE`，
    帮助 `Extra starting equipment for CT players in guardian modes`。
  - `sv_guardian_extra_equipment_t`：默认 `""`，flags `FCVAR_RELEASE`，
    帮助 `Extra starting equipment for Terrorist players in guardian modes`。
- 当前 `CCSPlayer::Spawn()`：
  - `BaseClass::Spawn()` 之后设置 Guardian 初始生命；
  - 随后发放 heavy assault suit，并在 2019 源码中已有逗号分隔装备解析模式
    （`V_SplitString` + `V_StripLeadingWhitespace` + `V_StripTrailingWhitespace`）。
- 本轮将额外装备发放放在 `BaseClass::Spawn()`/生命设置之后、heavy armor 之前。
- 2023 server 中这些 cvar 只查到初始化/析构引用；行为按帮助文本推断。

## 二、改动

修改 `server\cstrike15\cs_player.cpp`：

```cpp
extern ConVar sv_guardian_extra_equipment_ct;
extern ConVar sv_guardian_extra_equipment_t;

// CCSPlayer::Spawn(), after BaseClass::Spawn() and guardian health setup:
if ( CSGameRules() && CSGameRules()->IsPlayingCoopGuardian() )
{
    const char *pszExtraEquipment = NULL;
    if ( GetTeamNumber() == TEAM_CT )
        pszExtraEquipment = sv_guardian_extra_equipment_ct.GetString();
    else if ( GetTeamNumber() == TEAM_TERRORIST )
        pszExtraEquipment = sv_guardian_extra_equipment_t.GetString();

    if ( pszExtraEquipment && pszExtraEquipment[0] )
    {
        CUtlVector< char* > vecItems;
        V_SplitString( pszExtraEquipment, ",", vecItems );
        FOR_EACH_VEC( vecItems, i )
        {
            char *pszItem = vecItems[i];
            if ( !pszItem ) continue;
            V_StripLeadingWhitespace( pszItem );
            V_StripTrailingWhitespace( pszItem );
            if ( pszItem[0] )
                GiveNamedItem( pszItem );
        }
        vecItems.PurgeAndDeleteElements();
    }
}
```

补丁：`work\src_backfill\v43_guardian_extra_equipment.patch`

## 三、构建与验证

- v143 server 构建成功：`SERVER_EXIT=0`，0 个 error；`cs_player.cpp` 重编。
- 新 `server.dll`：13,143,552 字节，SHA-256
  `afa878f498dc7f416abe609f8c9311f802a3aa43e119c9536eb0a71b6854de96`。
- 上一版 `server.dll`（`ebcc19a7...`，13,144,064 字节）已备份为
  `csgo\bin\x64\server.dll.bak_preV43GuardianExtraEquip_20261215`。
- DLL 字符串计数：两个 cvar 名旧/新均为 1（本轮仅接入行为，无新增注册字符串）。
- 白名单缺失 cvar 警告保持 13 条 / 13 唯一。
- 本地 `de_dust2` 配合 `+sv_guardian_extra_equipment_ct item_hegrenade` 运行 40 秒存活；
  `Engine Error`=0、`Late precache`=0；`Failed to load models` 保持 2；
  `PrecacheScriptSound` 保持 3；无 csgo 崩溃事件。

## 四、边界

- 未在真实 Guardian/Coop 对局中验证 `item_hegrenade` 等额外装备是否按队伍实际发放
  （当前仅验证 cvar 加载、进图稳定性和代码路径存在）。
- 2023 server 中未发现该组 cvar 的直接游戏逻辑引用，行为依据帮助文本实现。
- `sv_guardian_refresh_ammo_for_items_on_waves` 仍未接线；其它 Guardian 行为待补。
- 官方安装、VPK、`vmtcache.txt` 未改；无残留游戏进程。
- 目标“23版x64源码层补齐”仍未完成，保持 active。

## 五、产物

- `work\src_backfill\v43_guardian_extra_equipment.patch`
- `work\src_backfill\cs_player.cpp.origV43`
- `work\x64test\v43_guardian_extra_equipment\server.dll`、`server.pdb`、`server_build.log`
- `work\x64test\v43_guardian_extra_equipment\client_console_v43_local_20261215.log`
- `work\x64test\v43_guardian_extra_equipment\v43_guardian_extra_equipment_evidence.txt`
