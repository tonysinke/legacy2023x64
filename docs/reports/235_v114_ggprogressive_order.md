# 235 · V114：Arms Race 随机武器顺序 cvar

- 日期：2026-12-16
- 关联：报告 234（V113）
- 状态：**新增 `sv_ggprogressive_autosniper_first` / `sv_ggprogressive_shotgun_last`（默认 1，RELEASE|REPLICATED|GAMEDLL）并接入随机 Arms Race 武器顺序。**

## 依据与改动

- 2023 cvar 表：两个 cvar 默认 `1`、flags `0x82004`（RELEASE|REPLICATED|GAMEDLL），help 为
  “Should auto snipers go first or regular snipers?”；
- `cs_gamerules.cpp` 的随机 Gun Game 武器生成：
  - `sv_ggprogressive_autosniper_first` 控制两名被选中狙击手在 progression 中的先后（自动狙击手优先/常规狙击手优先）；
  - `sv_ggprogressive_shotgun_last` 为 true 时把选中的霰弹枪延迟到其他类别（含手枪）之后追加；
- 未改变 `mp_ggprogressive_use_random_weapons` 关闭时的固定表路径。

补丁：`work\src_backfill\v114_v4_ggprogressive_order.patch`。

## 验证

- v143 server/client_panorama 构建均 `MSBUILD_EXIT=0`。
- 新 `server.dll`：13,190,144 字节，SHA-256
  `4f2dff8c0d7b068daf956b4f6817cb5148c766d23752bbded6a945af6ce6cf64`；
- 新 `client_panorama.dll`：24,855,552 字节，SHA-256
  `82abcd05513c6037d020607249d632fa552842b30f5893d751baf6f0b1048443`。
- 专用服务器 RCON `find sv_ggprogressive_` 显示两个 cvar 默认 `1`、replicated，以及 2023 help 文本。

## 边界

- 顺序语义按 2023 cvar 名/表和消费函数调用顺序重建，未逐条验证 2023 的完整随机列表排序；
- 未在实际 Arms Race 对局中验证随机武器序列。
