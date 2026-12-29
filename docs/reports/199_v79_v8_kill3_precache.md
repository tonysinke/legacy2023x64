# 199 · V79：补齐 2023 `UI.ArmsRace.Kill3` 预缓存

- 日期：2026-12-16
- 关联：报告 175（V8 squad wipe）、报告 197（1v1/Entry）
- 状态：**在 `CCSPlayer::Precache` 中补 `UI.ArmsRace.Kill3`；2023 的 Kill3 队列/触发逻辑仍未实现。**

## 依据

- 2023 `server.dll` 中 `UI.ArmsRace.Kill3` 字符串由 ArmsRace 向量处理函数（`0x10566790`）引用；
- 当前 2019 源码 Precache 中已有 `UI.ArmsRace.BecomeMatchLeader`、`BecomeTeamLeader`、`Demoted`、`LevelUp`，但没有 `Kill3`。

## 改动

`cs_player.cpp` 的 `CCSPlayer::Precache` 增加：

```cpp
PrecacheScriptSound( "UI.ArmsRace.Kill3" );
```

补丁：`work\src_backfill\v79_v8_kill3_precache.patch`。

## 验证

- v143 server 构建：`MSBUILD_EXIT=0`，0 error。
- 新 `server.dll`：13,160,960 字节，SHA-256
  `6240c289c1d948406f947f7c66b9d2367db63b6284e8526736478e79ea9b1241`。
- 本地 `de_dust2` 40 秒存活；`server.dll`/`client_panorama.dll` 已加载；
  `Host_NewGame`=2、`Engine Error`=0、`Unable to localize`=0；
  `PrecacheScriptSound`=3、`Failed to load models`=2、`multiply defined`=1、
  `Too many proxies`=0。

## 边界

- 未实现 2023 ArmsRace 向量队列中 Kill3 的触发/延时逻辑，仅补齐预缓存；未做 ArmsRace 运行时验证。
