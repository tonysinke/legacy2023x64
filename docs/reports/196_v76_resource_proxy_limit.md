# 196 · V76 尝试：新增 player_resource 合计数组触发代理上限，已回滚

- 日期：2026-12-16
- 关联：报告 191（2K 资源字段）、报告 194/195（新合计 producer）
- 状态：**在服务端 `CCSPlayerResource` 增加 5 个新合计 `CNetworkArray` 后，客户端报 `Too many proxies for datatable DT_CSPlayerResource.`，无法进入地图；已回滚该改动并恢复 V75 状态。**

## 尝试

为让客户端/UI 能读取已实现的 Flash/Utility 合计，在 `cs_player_resource.h/.cpp` 增加：
- `m_iMatchStats_UtilityCount_Total`
- `m_iMatchStats_UtilitySuccesses_Total`
- `m_iMatchStats_UtilityEnemies_Total`
- `m_iMatchStats_FlashCount_Total`
- `m_iMatchStats_FlashSuccesses_Total`

并为它们增加 SendProp、玩家更新写入和 -1 重置。

## 失败证据

- v143 server 构建成功（MSBUILD_EXIT=0）。
- 部署后客户端日志出现：
  `Too many proxies for datatable DT_CSPlayerResource.`
- 该次 smoke：`Host_NewGame=0`，地图未进入；`PrecacheScriptSound=0`、`Failed to load models=0` 等（因未进入地图）。
- 说明当前 `DT_CSPlayerResource` 不能再直接追加这 5 个网络数组；V71 加入的 2K 数组是此前可接受的最后一次增加。

## 回滚与恢复

- 从 `work\src_backfill\cs_player_resource.h.origV76` / `.cpp.origV76` 恢复文件。
- 首次恢复后 MSBuild 未重编（时间戳问题），已强制 touch 后重建。
- 恢复后的 `server.dll`：13,160,448 字节，SHA-256
  `e227cf25c76bed4f68b3997004d7fb8fceb30fe738f2b7947ae1be39f3507f29`。
- 重新 smoke：进程存活；`Host_NewGame=2`、`Engine Error=0`、`Unable to localize=0`、
  `PrecacheScriptSound=3`、`Failed to load models=2`、`multiply defined=1`、`PNG load error=0`、
  `Too many proxies=0`。

## 结论

- 新增 MatchStats 合计目前只能停留在服务端玩家/QMM/backup 层；要暴露到客户端 UI，需要：
  1. 减少/合并 `DT_CSPlayerResource` 的现有数组代理，或
  2. 使用打包数组/其他网络结构替代逐个 `CNetworkArray`，或
  3. 修改引擎对 datatable 代理数量的限制（本轮未实施）。
- 本轮无净源码变更；目标保持 active。
