# 201 · V81：修正 Entry/1v1/1v2 统计中的 victim 存活计数

- 日期：2026-12-16
- 关联：报告 197（V77 Entry/1v1/1v2 producer）
- 状态：**`PlayerKilled` 在 `Event_Killed` 将 victim 置为 `LIFE_DYING` 之前调用；统计队伍存活/死亡数时将 victim 视为已死，否则 Entry/1v1/1v2 条件无法触发。**

## 证据

- `CBasePlayer::Event_Killed`（`player.cpp:1795`）先调用
  `g_pGameRules->PlayerKilled( this, info )`，到 `player.cpp:1829` 才设置
  `m_lifeState = LIFE_DYING`；
- 因此 `PlayerKilled` 末尾遍历玩家时，victim 仍满足 `IsAlive()`。

## 改动

在 `cs_gamerules.cpp` 的 Entry/1v1/1v2 统计块中，统计完队伍存活/死亡数后：

```cpp
if ( pCSVictim->IsAlive() )
{
    nAlive[ nVictimTeam ]--;
    nDead[ nVictimTeam ]++;
}
```

使 team counts 与 2023 语义一致（victim 死亡后计数）。

补丁：`work\src_backfill\v81_v4_entry_victim_death_fix.patch`。

## 验证

- v143 server 构建：`MSBUILD_EXIT=0`，0 error。
- 新 `server.dll`：13,160,960 字节，SHA-256
  `83e57fda1e5d812dc0a8ae3bc346efa7f0871e858e728754affef13abaec52ae`。
- 本地 `de_dust2` 40 秒存活；`Host_NewGame`=2、`Engine Error`=0、`Unable to localize`=0；
  `PrecacheScriptSound`=3、`Failed to load models`=2、`multiply defined`=1、
  `Too many proxies`=0。

## 边界

- 仍未做实际 1v1/1v2/Entry 回合运行时验证；attacker 若同时死亡的处理沿用当前逻辑。
