# 160 · V45 候选：`mp_hostages_spawn_force_positions_xyz` 人质出生坐标

- 日期：2026-12-15
- 关联：报告 155（V40 注册该 cvar）
- 状态：**已在 `CCSGameRules::RestartRound()` 的人质选择块之后接入该 cvar：解析逗号分隔的 `x y z` 并移动前 N 个人质实体。默认空字符串保持原行为。**

## 一、候选与证据

- 2023 初始化数据（已由 V40 注册）：
  - 默认值 `""`，flags `FCVAR_REPLICATED | FCVAR_RELEASE`；
  - 帮助 `Comma separated list of xyz locations to force spawn positions, e.g. 'x1 y1 z1,x2 y2 z2'`。
- 当前 `CCSGameRules::RestartRound()` 中已有完整人质选择块：
  - 根据 `mp_hostages_max` 及预选索引/强制索引/最远距离/随机排除组选择人质；
  - 选择结束后 `g_Hostages` 保留最终人质列表。
- 本轮在 `g_Hostages` 选择结束后、coop mission/Guardian 波次初始化之前接入 `_xyz`：
  - `V_SplitString` 按逗号拆分；
  - 每条用 `sscanf("%f %f %f")` 解析；
  - 对第 i 条设置 `g_Hostages[i]` 的 `SetAbsOrigin` 和零速度。
- 2023 server 中该 cvar 仅查到初始化/析构引用；行为按帮助文本推断。

## 二、改动

修改 `shared\cstrike15\cs_gamerules.cpp`：

```cpp
// Optional explicit hostage spawn positions in x y z form
if ( mp_hostages_spawn_force_positions_xyz.GetString()[0] && g_Hostages.Count() > 0 )
{
    CUtlVector< char* > vecHostagePositions;
    V_SplitString( mp_hostages_spawn_force_positions_xyz.GetString(), ",", vecHostagePositions );
    FOR_EACH_VEC( vecHostagePositions, i )
    {
        if ( i >= g_Hostages.Count() )
            break;
        float flX = 0.0f, flY = 0.0f, flZ = 0.0f;
        if ( sscanf( vecHostagePositions[i], "%f %f %f", &flX, &flY, &flZ ) == 3 )
        {
            CHostage *pHostage = g_Hostages[i];
            if ( pHostage )
            {
                pHostage->SetAbsOrigin( Vector( flX, flY, flZ ) );
                pHostage->SetAbsVelocity( vec3_origin );
            }
        }
    }
    vecHostagePositions.PurgeAndDeleteElements();
}
```

补丁：`work\src_backfill\v45_hostage_xyz.patch`

## 三、构建与验证

- v143 server 构建成功：`SERVER_EXIT=0`，0 个 error；`cs_gamerules.cpp` 重编。
- 新 `server.dll`：13,145,088 字节，SHA-256
  `cb4d7684c7e340b983faae03d48fd12a31af5289618996d99277aebb82bbd547`。
- 上一版 `server.dll`（`47c5d9c6...`，13,144,576 字节）已备份为
  `csgo\bin\x64\server.dll.bak_preV45HostageXYZ_20261215`。
- DLL 字符串计数：cvar 名与帮助文本旧/新均为 1（本轮仅接入行为）。
- 白名单缺失 cvar 警告保持 13 条 / 13 唯一。
- 本地 `de_dust2` 配合 `+mp_hostages_spawn_force_positions_xyz "0 0 0"`
  运行 40 秒存活；`Engine Error`=0、`Late precache`=0；
  `Failed to load models` 保持 2；`PrecacheScriptSound` 保持 3；无 csgo 崩溃事件。

## 四、边界

- 未在真实对局中验证人质实际出现在指定坐标（仅验证 cvar 加载、代码路径与进图稳定性）。
- 本轮只移动前 N 个人质；输入格式错误的条目会被忽略；不做地面吸附/边界校验。
- 2023 server 中该 cvar 的直接逻辑使用位置未确认，行为依据帮助文本推断。
- 官方安装、VPK、`vmtcache.txt` 未改；无残留游戏进程。
- 目标“23版x64源码层补齐”仍未完成，保持 active。

## 五、产物

- `work\src_backfill\v45_hostage_xyz.patch`
- `work\src_backfill\cs_gamerules.cpp.origV45`
- `work\x64test\v45_hostage_xyz\server.dll`、`server.pdb`、`server_build.log`
- `work\x64test\v45_hostage_xyz\client_console_v45_local_20261215.log`
- `work\x64test\v45_hostage_xyz\v45_hostage_xyz_evidence.txt`
