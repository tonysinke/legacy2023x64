# 234 · V113：`bot_ignore_enemies` 调试开关

- 日期：2026-12-16
- 关联：报告 233（V112）
- 状态：**新增 `bot_ignore_enemies`（默认 0，CHEAT|REPLICATED）；开启时 `CCSBot::Update` 将识别到的敌人威胁视为空。**

## 依据与改动

- 2023 cvar 表：`bot_ignore_enemies` 默认 `0`、flags `0x6000`（CHEAT|REPLICATED），
  help “If nonzero, bots will ignore enemies (for debugging).”；
- 2023 消费函数在识别敌人后读取该 cvar，非零时将威胁结果置 0；
- `cs_bot_update.cpp` 新增该 cvar，并在 `CCSPlayer *threat = GetRecognizedEnemy();` 后按 cvar 将 `threat` 置空。

补丁：`work\src_backfill\v113_v4_bot_ignore_enemies.patch`。

## 验证

- v143 server 构建 `MSBUILD_EXIT=0`；client 未改，保持 V112。
- 新 `server.dll`：13,188,096 字节，SHA-256
  `4ef99fe067804ccf6eb03ab4894549f8014732f4122cf69eabf18839483bdaf8`；
- 专用服务器 RCON `find bot_ignore_enemies` 显示 `= "0" game cheat replicated` 及 2023 help 文本。

## 边界

- 只在 `CCSBot::Update` 的威胁识别处门控；不保证覆盖所有已有敌人交互/听觉反应路径；
- 未做开启 cvar 的 bot 行为运行时验证。
