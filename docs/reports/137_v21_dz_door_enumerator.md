# 137 · V21 候选：bot 门/可破坏枚举补 `dz_door*`

- 日期：2026-12-15
- 关联：报告 99（候选质量审计）、V11+ 候选重基线
- 状态：**已把 `dz_door*` 纳入 `CBotDoorEnumerator` 与 `CBotBreakableEnumerator` 的门过滤。**

## 一、候选与反编译证据

候选表中两个函数均缺失 `dz_door*`：

| 2023 入口/大小 | 2019 入口/大小 | 候选表名称 | 反编译实际函数体 |
|---|---:|---|---|
| `0x104eee20` / 295 | `0x104a0f30` / 192 | `CBotBreakableEnumerator::EnumElement` | `func_door*`/`prop_door*` 分支与 `CBaseDoor`/`CBasePropDoor` 门状态检查 → 实际匹配 `CBotDoorEnumerator::EnumElement` |
| `0x10574420` / 291 | `0x101b9c40` / 944 | `IsWalkableTraceLineClear` | 类名过滤链（`func_breakable`、`func_brush`、`prop_dynamic`、`prop_counter`、`dz_door*`、`func_door*`、`prop_door*`）；overlay 名称与函数体不符 |

- 当前 `CDZDoor` 定义：`class CDZDoor : public CPropDoorRotatingBreakable`（属于 CBasePropDoor 门家族）。
- 当前 `CBotDoorEnumerator::EnumElement`（`shared\obstacle_pushaway.h`）只处理
  `func_door*`/`prop_door*`；`CBotBreakableEnumerator` 的父门过滤也只检查
  `func_door*`/`prop_door*`，缺少 `dz_door*`。

## 二、改动

修改 `src\game\shared\obstacle_pushaway.h`：

1. `CBotBreakableEnumerator::EnumElement` 的父/自身门过滤新增：
   - `FClassnameIs( pEnt->GetParent(), "dz_door*" )`
   - `FClassnameIs( pEnt, "dz_door*" )`
2. `CBotDoorEnumerator::EnumElement` 的 `prop_door*` 分支扩展为：
   ```cpp
   else if ( FClassnameIs( pEnt, "prop_door*" ) || FClassnameIs( pEnt, "dz_door*" ) )
   ```
   继续复用 `dynamic_cast<CBasePropDoor*>` 与 `IsDoorOpening()`/`IsDoorClosing()` 检查；
   `CDZDoor` 经 `CPropDoorRotatingBreakable` 派生自 `CBasePropDoor`。

补丁：`work\src_backfill\v21_dz_door_enumerator.patch`

## 三、构建与验证

- v143 server 构建成功：`SERVER_EXIT=0`，0 个 error；`obstacle_pushaway.h` 改动导致相关源文件重编。
- 新 `server.dll`：13,131,776 字节，SHA-256
  `e757146f725c9cc035fcc538d2739e01ae7cf319392fd5d770dac290c529fd37`。
- 上一版 `server.dll`（`46b68d25...`）已备份为
  `csgo\bin\x64\server.dll.bak_preV21DZDoor_20261215`。
- DLL 字符串计数：`dz_door*` 旧=0 → 新=1。
- 本地 `de_dust2` 40 秒进图存活；`Engine Error`=0、`Late precache`=0；
  `Failed to load models` 保持 2；`PrecacheScriptSound` 保持 3（报告 133 的
  `Survival.VO.Taunt4a` 数据缺口）；日志未出现 `dz_door`，无 csgo 崩溃事件。

## 四、边界

- 候选表/overlay 的两个函数名与反编译体不完全一致；本轮按函数体和当前类层次
  更新了 bot 门/可破坏枚举。另一个类名过滤函数（候选标为 `IsWalkableTraceLineClear`）
  的具体当前函数归属仍未完全解决，未修改 `nav_generate.cpp`。
- 未在 Danger Zone 地图中实际运行 bot 门导航与破坏流程；运行时行为未验证。
- 官方安装、VPK、`vmtcache.txt` 未改；无残留游戏进程。
- 目标“23版x64源码层补齐”仍未完成，保持 active。

## 五、产物

- `work\src_backfill\v21_dz_door_enumerator.patch`
- `work\src_backfill\obstacle_pushaway.h.origV21`
- `work\x64test\v21_dz_door\server.dll`、`server.pdb`、`server_build.log`
- `work\x64test\v21_dz_door\client_console_v21_local_20261215.log`
- `work\x64test\v21_dz_door\v21_dz_door_evidence.txt`
