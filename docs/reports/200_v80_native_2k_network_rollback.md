# 200 · V80：回滚非原生的 2K 网络/UI 改动

- 日期：2026-12-16
- 关联：报告 191（V71 2K 资源字段）、报告 193（V73 客户端 2K UI）、报告 196（代理上限）、报告 198（engine 上限）
- 状态：**确认官方 2023 `server.dll`/`client_panorama.dll` 都没有 `m_iMatchStats_2k_Total`/`stat_d_2k` 字符串，2K 只是服务端/GC/备份统计；已回滚 V71/V73 的网络与 UI 改动，仅保留 `m_iEnemy2Ks` 服务端字段/QMM/backup Load。**

## 证据

- 官方 2023 x86 `links\legacy_install\csgo\bin\server.dll`：不含 `m_iMatchStats_2k_Total`；
- 官方 2023 x86 `links\legacy_install\csgo\bin\client_panorama.dll`：不含 `m_iMatchStats_2k_Total`、不含 `stat_d_2k`；
- 官方 2023 x86 `engine.dll` 的 datatable proxy 限制同样为 64（`cmp ..., 0x40`），当前源码 `MAX_PROXY_RESULTS=64`。

因此 V71 新增的 `CCSPlayerResource` 2K 网络数组和 V73 的客户端 RecvProp/`2K` matchstats UI 并非 2023 原生行为，已回滚。

## 改动

- 恢复 `cs_player_resource.h/.cpp` 至加入 2K 数组前状态（移除 `m_iMatchStats_2k_Total` SendProp/更新/重置）；
- 恢复 `c_cs_playerresource.h/.cpp` 与 `uicomponent_matchstats.cpp` 至加入 2K UI 前状态；
- 保留：
  - V66 的服务端 `m_iEnemy2Ks` 字段、2K 计数、QMM `m_numEnemy2Ks`、Load `enemy2Ks`；
  - V78 的 `ResetMatchStatsTotals` 修复。

## 验证

- v143 server 与 client_panorama 均构建成功（MSBUILD_EXIT=0）。
- 新 `server.dll`：13,160,960 字节，SHA-256
  `1d8045437ef3152473ce2e32cee965b72a3cdcc9c94a915db819d2925d8bf8f0`。
- 新 `client_panorama.dll`：24,851,968 字节，SHA-256
  `8f3bd4832cdbb2003e23ebde038bac6d5f287c7b6a09dd56b2ae144885bdebbf`。
- 本地 `de_dust2` 40 秒存活；`server.dll`/`client_panorama.dll` 已加载；
  `Host_NewGame`=2、`Engine Error`=0、`Unable to localize`=0；
  `PrecacheScriptSound`=3、`Failed to load models`=2、`multiply defined`=1、
  `PNG load error`=0、`Too many proxies`=0。

## 边界

- V71/V73 报告中的 2K 网络/UI 结论作废；`enemy2Ks` 的服务端备份/QMM 统计仍有效。
- 未重新尝试向 `DT_CSPlayerResource` 增加新合计数组；新合计保持服务端/QMM/backup 层。
