# 132 · V11 候选：`CPhysPropLootCrate::Precache` 补 `Survival.BonusAward`

- 日期：2026-12-15
- 关联：报告 99（候选质量审计/重基线）、V11+ 候选验证
- 状态：**已确认并回填 `CPhysPropLootCrate::Precache` 的 `Survival.BonusAward` 预缓存字符串。**

## 一、候选与证据

- 候选表 `work\server_2019_2023_string_delta_candidates_filtered.csv`：
  - 2023 入口 `0x105854a0`，大小 355；2019 `0x107b0720`，大小 304；
  - 置信度 `A_unique_string`，`23_only_count=1`，样本字符串 `Survival.BonusAward`。
- overlay 确认 `0x105854a0` 为
  `CPhysPropLootCrate::Precache`（`br_items.cpp`）。
- 2023 反编译显示该函数在原有 11 条 `PrecacheScriptSound` 之后明确新增：
  `PrecacheScriptSound("Survival.BonusAward")`。
- 当前源码 `CPhysPropLootCrate::Precache` 只有到
  `PrecacheScriptSound("Survival.ParadropBeacon")` 为止的列表，缺少该条；
  其后的 survival config 模型预缓存循环与 `BaseClass::Precache()` 已存在。

## 二、改动

修改文件：`src\game\shared\cstrike15\br_items.cpp`

在 `CPhysPropLootCrate::Precache` 的：

```cpp
PrecacheScriptSound( "Survival.ParadropBeacon" );
```

后新增：

```cpp
PrecacheScriptSound( "Survival.BonusAward" );
```

补丁：`work\src_backfill\br_items_precache_bonusaward.patch`

## 三、构建与验证

- v143 server 构建成功：`SERVER_EXIT=0`，0 个 error；`br_items.cpp` 重编。
- 新 `server.dll`：13,130,240 字节，SHA-256
  `8aea21c4afcb137e90634fdd4df6f80cd55bbc202b58e22028e1ed6dad06aa07`。
- 上一版 `server.dll`（`53309708...`）已备份为
  `csgo\bin\x64\server.dll.bak_preV11BonusAward_20261215`。
- 字符串计数：旧 DLL 中 `Survival.BonusAward`=0，新 DLL 中=1。
- 本地 `de_dust2` 40 秒进图存活；`Engine Error`=0、`Late precache`=0，无 csgo 崩溃事件；既有 2 条模型加载失败与 2 条 sound script 预缓存失败没有增加。

## 四、边界

- 新增的是声音预缓存字符串；`CPhysPropLootCrate::Precache` 在本地 `de_dust2` 测试中未被触发（客户端日志中没有 `Survival.BonusAward`），因此 Danger Zone/带 loot crate 的地图运行时触发未验证。
- 2023 函数的 survival config 模型预缓存循环在 2019 源码中已有等价逻辑；本轮只回填已核验的新字符串，未重写循环。
- 该条目不改变 V1–V10 的待办状态；V11+ 候选仍有大量剩余。
- 官方安装、VPK、`vmtcache.txt` 未改；无残留游戏进程。
- 目标“23版x64源码层补齐”仍未完成，保持 active。

## 五、产物

- `work\src_backfill\br_items_precache_bonusaward.patch`
- `work\src_backfill\br_items.cpp.origV11BonusAward`
- `work\x64test\v11_bonus_award\server.dll`、`server.pdb`、`server_build.log`
- `work\x64test\v11_bonus_award\client_console_v11bonus_local_20261215.log`
- `work\x64test\v11_bonus_award\v11_bonus_award_evidence.txt`
