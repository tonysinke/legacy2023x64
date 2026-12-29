# 191 · V71：服务端 `CCSPlayerResource` 增加 2K 合计网络字段

- 日期：2026-12-16
- 关联：报告 186（V66 `m_iEnemy2Ks`）
- 状态：**服务端玩家资源新增 `m_iMatchStats_2k_Total` SendProp，按每玩家 `m_iEnemy2Ks` 更新并重置为 -1；客户端 RecvProp/UI 尚未添加。**

## 改动

- `cs_player_resource.h`：新增 `CNetworkArray(int, m_iMatchStats_2k_Total, MAX_PLAYERS + 1)`。
- `cs_player_resource.cpp`：新增 SendPropArray3；更新循环设置 `pPlayer->m_iEnemy2Ks`；重置循环置 -1。

补丁：`work\src_backfill\v71_v4_2k_resource.patch`。

## 验证

- v143 server 构建：`MSBUILD_EXIT=0`，0 error。
- 新 `server.dll`：13,159,936 字节，SHA-256
  `81de480e649dc9cf67dabcaecab04749edb3f9b5a27185ac5ddb4aafcba4b907`。
- 本地 `de_dust2` 40 秒存活；`Host_NewGame`=2、`Engine Error`=0、`Unable to localize`=0；
  `PrecacheScriptSound`=3、`Failed to load models`=2、`multiply defined`=1。

## 边界

- 未添加客户端 `C_CSPlayerResource` RecvProp、matchstats/观战 UI 的 2K 展示；未做 2K 网络/运行时验证。
