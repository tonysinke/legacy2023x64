# 243 · V122：`player_ping` token 与命令

- 日期：2026-12-16
- 关联：报告 242（V121）
- 状态：**新增 `player_ping_token_cooldown` 对应的 5-token 刷新逻辑与 `player_ping` 命令；命令沿视线 trace 并触发 `player_ping` 事件。**

## 依据与改动

- 2023 cvar：`player_ping_token_cooldown`（默认 20，RELEASE|CHEAT），help 说明玩家有 5 个 ping token；
- 2023 反编译 helper 维护 5 个过期时间戳，依次查找已过期槽位并设置为 `curtime + cooldown`；
- `CCSPlayer` 新增 `m_flPingTokenTimes[5]`、`ConsumePingToken()`，构造函数初始化为 -1；
- `ClientCommand` 新增 `player_ping`：消耗 token，沿视线做 line trace，创建并触发 `player_ping` 事件（字段 `x/y/z/entityid`）。

补丁：`work\src_backfill\v122_v4_player_ping.patch`。

## 验证

- v143 server 构建 `MSBUILD_EXIT=0`；client 未改，保持 V121。
- 新 `server.dll`：13,198,336 字节，SHA-256
  `4cae7dded8796317260ce512cfea544dd2ba266234cd7f4818c8bd7ced6e32d2`。

## 边界

- 未实现客户端 `C_PlayerPing`/ping 标记显示；
- 未验证 `player_ping` 命令参数形态（当前按无参视线 trace 实现）及事件字段是否与客户端一致；
- 未做运行时验证。
