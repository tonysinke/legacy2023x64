# 223 · V102：补齐 2023 Survival 音效 Precache

- 日期：2026-12-16
- 关联：报告 126（音效 precache 回填）、报告 222（V101）
- 状态：**补齐 6 个 2023 缺失的 Survival 音效 precache；bumpmine/shield 武器本体仍未实现。**

## 改动

`cs_player.cpp` 的 `PrecacheScriptSound` 列表新增：

- `Survival.BumpIdle`
- `Survival.BumpMineDetonate`
- `Survival.BumpMinePreDetonate`
- `Survival.BumpMineSetArmed`
- `Survival.BumpMineThrow`
- `Survival.ShieldPush`

这些名称在 2023 官方资源中对应已存在的 bumpmine/shield 音效；本次只补源码 precache，不添加武器逻辑。

补丁：`work\src_backfill\v102_v4_survival_sound_precache.patch`。

## 验证

- v143 server 构建 `MSBUILD_EXIT=0`（client 未改，保持 V101）。
- 新 `server.dll`：13,184,000 字节，SHA-256
  `13f14ee1ecbedcd832f217e2ecf236eed687917cd629c556e3ee6d96ad4c0667`；
- client 保持 `5a8d1c85...`。
- 使用干净 console.log 运行本地 `de_dust2` 40 秒：存活；
  `Unable to localize`=0、`Engine Error`=0、`Host_NewGame`=2；
  `PrecacheScriptSound`=3（与历史基线一致，未新增缺失音效）、
  `Failed to load models`=2、`multiply defined`=1、`PNG load error`=0、`Too many proxies`=0。

## 边界

- 仅补 precache；2023 的新 bumpmine 与 shield 武器/装备逻辑仍缺失。
