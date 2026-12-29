# 130 · V10 对齐：`CSWeaponDrop` 直接调用路径的 healthshot 堆叠保护

> 更新（报告 131）：已抽出 `CItem_Healthshot::CreateDroppedHealthshot()`，`CSWeaponDrop` 的 Ammo>1 路径改为扣一发、创建新 healthshot、设置 previous owner 并切换 `pWeapon` 后继续常规掉落流程；报告 130 的提前返回实现被替换。详见 [reports/131_v10_healthshot_create_continue.md](131_v10_healthshot_create_continue.md)。

- 日期：2026-12-15
- 关联：报告 99（V10 差异）、报告 129（NO_STEAM `DropHealthshot` 回退修复）
- 状态：**已为 `CSWeaponDrop` 的直接调用路径补上 healthshot 堆叠保护，并复用报告 129 的 NO_STEAM 拾取物回退。** 2023 的完整 healthshot 生成/继续掉落流程仍是近似实现，未逐行移植。

## 一、2023 证据

- overlay 确认 2023 `0x10474b70` 是
  `CCSPlayer::CSWeaponDrop(CBaseCombatWeapon *, Vector, bool)`（Vector 重载），
  2019 对应 `0x103e9820`。
- 2023 Vector 重载开头包含 healthshot 处理：
  - 通过 `weapon_healthshot` 物品定义/武器类型检查识别 healthshot；
  - 读取 `AMMO_TYPE_HEALTHSHOT` 弹药数；
  - 弹药 >1 时消耗一发、通过直接创建/生成路径创建一个新的 healthshot 拾取物，
    然后把后续 `CSWeaponDrop` 的 `pWeapon` 指向这个新实体并继续走常规掉落逻辑；
  - 另有 `GetWeaponType()==9` 的第二条 healthshot 检查分支。

## 二、当前实现与缺口

- 手动丢弃路径已经通过 `CCSPlayer::DropWeapon` 的 healthshot 特判调用
  `CItem_Healthshot::DropHealthshot()`；报告 129 修复了该函数在 NO_STEAM 下
  扣弹却不生成拾取物的问题。
- 但直接调用 `CSWeaponDrop(healthshot, ...)` 的路径（如死亡掉落）没有堆叠拆分：
  当前会沿用通用掉落逻辑，可能把整个 healthshot 堆叠当作一个武器掉落。

## 三、本轮改动

修改 `src\game\server\cstrike15\cs_player.cpp` 的 Vector 重载：

```cpp
if ( CItem_Healthshot *pHealthshot = dynamic_cast< CItem_Healthshot* >( pWeapon ) )
{
    if ( pHealthshot->GetPlayerOwner() == this )
    {
        int nHealthAmmo = GetAmmoCount( pHealthshot->GetPrimaryAmmoType() );
        if ( nHealthAmmo < 1 )
            return false;
        if ( nHealthAmmo > 1 )
        {
            pHealthshot->DropHealthshot();
            return true;
        }
    }
}
```

- 覆盖直接调用路径及死亡掉落；
- 通过 `GetPlayerOwner() == this` 限定到当前玩家持有的武器，避免吞掉非所属武器的掉落；
- 弹药 0 时返回 false；弹药 >1 时调用报告 129 已修复的 `DropHealthshot()`；
- 手动 `DropWeapon` 路径保持不变，不会重复处理。

补丁：`work\src_backfill\cs_weapondrop_healthshot_stack_guard.patch`

## 四、构建与验证

- v143 server 构建成功：`SERVER_EXIT=0`，0 个 error；`cs_player.cpp` 重编。
- 新 `server.dll`：13,129,216 字节，SHA-256
  `51e77f3773e502eb373ce66986b4b5692ed280b4c6b7844c19d0206227a3ebe2`。
- 上一版 `server.dll`（`9a854129...`）已备份为
  `csgo\bin\x64\server.dll.bak_preV10Drop_20261215`。
- 本地 `de_dust2` 40 秒进图存活；`Engine Error`=0、`Late precache`=0，无 csgo 崩溃事件；仅有既有的 2 条模型加载失败与 2 条 sound script 预缓存失败。

## 五、边界

- 2023 实现是“创建新 healthshot 实体后把 `pWeapon` 切换过去并继续 CSWeaponDrop”；
  当前实现是调用已修复的 `DropHealthshot()` 后立即返回。净效果是消耗一发并掉落一个
  healthshot，但不会对新拾取物再走完整的 CSWeaponDrop 后续逻辑（如 Survival 高亮、
  额外状态字段等）。
- 未在实际游戏内执行 >1 healthshot 的死亡掉落或直接 `CSWeaponDrop` 运行时验证。
- V10 2023 的逐行重构仍待完成；报告 129 的 NO_STEAM 回退与本轮 guard 为底层行为和
  直接调用路径提供了可用实现。
- 官方安装、VPK、`vmtcache.txt` 未改；无残留游戏进程。
- 目标“23版x64源码层补齐”仍未完成，保持 active。

## 六、产物

- `work\src_backfill\cs_weapondrop_healthshot_stack_guard.patch`
- `work\src_backfill\cs_player.cpp.origV10Drop`
- `work\x64test\v10_drop_guard\server.dll`、`server.pdb`、`server_build.log`
- `work\x64test\v10_drop_guard\client_console_v10drop_local_20261215.log`
- `work\x64test\v10_drop_guard\v10_drop_guard_evidence.txt`
