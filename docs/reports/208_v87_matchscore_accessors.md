# 208 · V87：补 `CCSMatch` 半场/加时分数访问器（Save 前置）

- 日期：2026-12-16
- 关联：报告 198（V4 Save 仍为空 stub）
- 状态：**为重建 `SaveRoundDataInformation` 增加 `CCSMatch` 的 FirstHalf/SecondHalf/Overtime 分数和 `m_nOvertimePlaying` 公共访问器；本轮无行为变化。**

## 改动

`cs_gamerules.h` 的 `CCSMatch` 增加：

```cpp
int GetCTScoreFirstHalf() const;
int GetCTScoreSecondHalf() const;
int GetCTScoreOvertime() const;
int GetTerroristScoreFirstHalf() const;
int GetTerroristScoreSecondHalf() const;
int GetTerroristScoreOvertime() const;
int GetOvertimePlaying() const;
```

这些是 Save 写出 `FirstHalfScore/team1|team2`、`SecondHalfScore/*`、`OvertimeScore/*` 所需的数据入口；当前 Load 已读取这些 key。

补丁：`work\src_backfill\v87_v4_matchscore_accessors.patch`。

## 验证

- v143 server/client_panorama 构建均 `MSBUILD_EXIT=0`。
- 新 `server.dll` SHA-256 `9db67a1289d0405ad389132ce7299f5147f435f799a3a588809474f09eeb9c08`；
- 新 `client_panorama.dll` SHA-256 `96f10f063383465d572eef500af02066b98457982bdda9a3f5c2c9b0fa82a168`。
- 本地 `de_dust2` 40 秒存活；`Host_NewGame`=2、`Engine Error`=0、`Unable to localize`=0；
  `PrecacheScriptSound`=3、`Failed to load models`=2、`multiply defined`=1、
  `Too many proxies`=0。

## 边界

- 仅增加访问器，无运行时行为变化；`SaveRoundDataInformation` 仍未实现。
