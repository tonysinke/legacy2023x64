# 142 · V27 候选：`BumpWeapon` 生存模式拾取链新增 `weapon_bumpmine`

- 日期：2026-12-15
- 关联：报告 99（候选质量审计）、V11+ 候选重基线
- 状态：**已按 2023 结构在生存模式物品拾取链补入 `weapon_bumpmine` 分支；该分支当前依赖尚未实现的 bumpmine 武器类。**

## 一、候选与证据

- 候选：2023 `0x1047f4c0`（2547 字节），2019 同函数 2608 字节，`A_unique_string`；
  缺失字符串 `weapon_bumpmine`。
- 2023 反编译在 `CCSPlayer::BumpWeapon` 的生存模式物品拾取链中，按顺序检查：
  - melee；
  - `weapon_breachcharge`；
  - **`weapon_bumpmine`**；
  - `weapon_tablet`；
  并在对应分支用 `Weapon_OwnsThisType("weapon_bumpmine")` 判断是否已持有。
- 当前源码在同一链中只有 `WEAPON_BREACHCHARGE` 与 `WEAPON_TABLET`，
  缺少 bumpmine 分支；同时当前 2019 源码没有 `WEAPON_BUMPMINE` 武器类型枚举或
  `weapon_bumpmine` 武器类（仅有 `Survival.BumpMinePickUp` 音效名）。

## 二、改动

修改 `src\game\server\cstrike15\cs_player.cpp` 的 `CCSPlayer::BumpWeapon`：

```cpp
if ( pWeapon->IsA( WEAPON_BREACHCHARGE ) )
    bPickupSurvivalItem = !Weapon_OwnsThisType( "weapon_breachcharge" );
else if ( FClassnameIs( pWeapon, "weapon_bumpmine" ) )
    bPickupSurvivalItem = !Weapon_OwnsThisType( "weapon_bumpmine" );
else if ( pWeapon->IsA( WEAPON_TABLET ) )
    bPickupSurvivalItem = !Weapon_OwnsThisType( "weapon_tablet" );
```

由于当前源码没有 `WEAPON_BUMPMINE` 类型枚举，使用 `FClassnameIs` 检查类名；
`Weapon_OwnsThisType` 的第二个检查与 2023 一致。

补丁：`work\src_backfill\v27_bumpmine_pickup.patch`

## 三、构建与验证

- v143 server 构建成功：`SERVER_EXIT=0`，0 个 error；`cs_player.cpp` 重编。
- 新 `server.dll`：13,132,288 字节，SHA-256
  `1598138a86b059597ed40384b51dbb25ec62abf956174dc33ae452cbc7c7fef7`。
- 上一版 `server.dll`（`31b5c74e...`，13,131,776 字节）已备份为
  `csgo\bin\x64\server.dll.bak_preV27BumpMine_20261215`。
- DLL 字符串计数：`weapon_bumpmine` 旧=0 → 新=1。
- 本地 `de_dust2` 40 秒进图存活；`Engine Error`=0、`Late precache`=0；
  `Failed to load models` 保持 2；`PrecacheScriptSound` 保持 3（报告 133 的
  `Survival.VO.Taunt4a` 数据缺口）；V26 的 59 条白名单缺失 cvar 警告保持不变；无崩溃事件。

## 四、边界

- 当前 2019 源码没有 `weapon_bumpmine` 武器类、类型枚举及相关物品功能，
  因此新分支在现有内容下不会命中；它是对 2023 `BumpWeapon` 的结构性回填。
- 未进行 bumpmine 实际拾取/持有运行时测试；后续需要实现 bumpmine 武器类与数据后才能真正生效。
- 官方安装、VPK、`vmtcache.txt` 未改；无残留游戏进程。
- 目标“23版x64源码层补齐”仍未完成，保持 active。

## 五、产物

- `work\src_backfill\v27_bumpmine_pickup.patch`
- `work\src_backfill\cs_player.cpp.origV27`
- `work\x64test\v27_bumpmine\server.dll`、`server.pdb`、`server_build.log`
- `work\x64test\v27_bumpmine\client_console_v27_local_20261215.log`
- `work\x64test\v27_bumpmine\v27_bumpmine_evidence.txt`
