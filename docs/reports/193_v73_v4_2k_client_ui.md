# 193 · V73：客户端 2K RecvProp 与 matchstats UI

- 日期：2026-12-16
- 关联：报告 191（服务端 2K SendProp）
- 状态：**客户端 `C_CSPlayerResource` 接收 `m_iMatchStats_2k_Total`；matchstats UI 新增 `2k` 统计项（位于枚举/表末尾，避免改变既有索引）。**

## 改动

- `c_cs_playerresource.h/.cpp`：新增 `m_iMatchStats_2k_Total` RecvProp 与重置。
- `uicomponent_matchstats.cpp`：
  - 枚举末尾新增 `STAT_2K`；
  - `s_matchStats` 末尾新增 `"2k"` 定义；
  - per-round case：`Kills == 2`；
  - total case：读取客户端 2K 合计。

补丁：`work\src_backfill\v73_v4_2k_client_ui.patch`。

## 验证

- v143 client_panorama 构建：`MSBUILD_EXIT=0`，0 error。
- 新 `client_panorama.dll`：24,851,968 字节，SHA-256
  `428314fddd0b040ce47ad94275b1d9fe43a84263a17c1599627ee2b82f523e56`。
- 部署测试运行目录后本地 `de_dust2` 40 秒：进程存活，模块列表加载
  `client_panorama.dll` 与 `server.dll`；`Host_NewGame`=2、`Engine Error`=0、
  `Unable to localize`=0；`PrecacheScriptSound`=3、`Failed to load models`=2、
  `multiply defined`=1。

## 边界

- 未做 matchstats UI 视觉/数值验证；未改观战面板（specplayer）的 2K 展示；server 侧无新改动，仍为 V72。
