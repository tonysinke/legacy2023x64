# 229 · V108：Arms Race / Deathmatch 击杀达标奖励健康针

- 日期：2026-12-16
- 关联：报告 228（V107）
- 状态：**新增 2023 两个击杀阈值 cvar，并在 `CCSGameRules::PlayerKilled` 中按 Arms Race/Deathmatch 模式及连续击杀数发放 healthshot。**

## 依据

- 2023 cvar 表：
  - `mp_tdm_healthshot_killcount` = `3`（RELEASE|REPLICATED），help “Grant healthshots in team deathmatch after n kills”；
  - `mp_ggprogressive_healthshot_killcount` = `3`（RELEASE|REPLICATED），help “Grant healthshots in arms race after n kills”；
- 2023 消费逻辑 `0x104145A0`：读取玩家击杀数/连杀字段，若 `% n == 0` 且玩家未持有 `weapon_healthshot`，则发放。

## 改动

`cs_gamerules.cpp`：

- 新增上述两个 cvar；
- `CCSGameRules::PlayerKilled` 在 `BaseClass::PlayerKilled` 后，对有效击杀且击杀者为玩家的情况：
  - `CS_GameType_GunGame` + `GunGame_Progressive` 使用 `mp_ggprogressive_healthshot_killcount`；
  - `CS_GameType_GunGame` + `GunGame_Deathmatch` 使用 `mp_tdm_healthshot_killcount`；
  - 玩家 `GetKillStreak()` 为阈值非零倍数且未持有 healthshot 时 `GiveNamedItem("weapon_healthshot")`。

补丁：`work\src_backfill\v108_v4_healthshot_killcount.patch`。

## 验证

- v143 server/client_panorama 构建均 `MSBUILD_EXIT=0`。
- 新 `server.dll`：13,187,072 字节，SHA-256
  `a9e24dc3c09ee3e92075ace91baf61e3596fb303b4786872173fa7ed8266d3f3`；
- 新 `client_panorama.dll`：24,854,528 字节，SHA-256
  `7e74d4815eda4cd82f70a2a65f7f3fe810b9012ec92d7e6dd1f041f4a60b1422`。
- 专用服务器 RCON `find healthshot_killcount` 显示两个 cvar 默认值为 `3` 且 help 文本正确。

## 边界

- 未在 Arms Race / Deathmatch 实际对局中完成击杀奖励运行时验证。
