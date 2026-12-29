# 192 · V72：V4 `exojump` 备份字段与 Load

- 日期：2026-12-16
- 关联：报告 183–191（V4 Load 回填）
- 状态：**新增服务端 `m_bHasExoJump`，构造清零并在 Load 读取 `exojump`；尚无 exojump 升级/网络/运行时效果。**

## 改动

- `cs_player.h`：新增 `bool m_bHasExoJump;`。
- `cs_player.cpp`：构造函数清零。
- `cs_gamerules.cpp`：`LoadRoundDataInformation` 在玩家物品/装备恢复块中设置：
  `pPlayer->m_bHasExoJump = kvPlayerData->GetBool("exojump");`。

依据：2023 Load 反编译读取 `"exojump"` 后调用升级 helper；当前源码没有 exojump 状态，本轮先补字段与备份读取。

补丁：`work\src_backfill\v72_v4_exojump.patch`。

## 验证

- v143 server 构建：`MSBUILD_EXIT=0`，0 error。
- 新 `server.dll`：13,159,936 字节，SHA-256
  `d0cb71cfdafb9884d26dd1bc192a6ff65620df02640e468e256aa06e16e534f3`。
- 本地 `de_dust2` 40 秒存活；`Host_NewGame`=2、`Engine Error`=0、`Unable to localize`=0；
  `PrecacheScriptSound`=3、`Failed to load models`=2、`multiply defined`=1。

## 边界

- 未实现 exojump 升级给予/跳跃效果、client/UI/网络复制及 Save；只完成备份字段/读取层。
