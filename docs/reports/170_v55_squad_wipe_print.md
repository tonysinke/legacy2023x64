# 170 · V55 候选：V8 squad wipe 文字提示（ClientPrint）+ 客户端 HUD token fallback

- 日期：2026-12-15
- 关联：报告 168（V8 payout）、报告 169（V8 event）
- 状态：**已加入 `ClientPrint(pAttacker, HUD_PRINTCENTER, "#Survival_SquadWipePayout", CFmtStr("%d", reward))`，并在 `ClientModeCSNormal::Init` 为 HUD 本地化注册 3 个 survival token 的 `g_pVGuiLocalize` fallback；未做 Danger Zone 运行时触发验证。**

## 一、源码改动

### 1. Server `ClientPrint`

在 `shared\cstrike15\cs_gamerules_survival.cpp` 的 squad wipe payout 分支、`AddAccount` 与事件创建之间新增：

```cpp
ClientPrint( pAttacker, HUD_PRINTCENTER, "#Survival_SquadWipePayout", CFmtStr( "%d", nReward ) );
```

- 位置与 2023 `OnPlayerKilled` 反编译中的 payout 文字提示对应；
- 使用 `CFmtStr( "%d", nReward )` 格式化金额；
- 补丁：`work\src_backfill\v55_squad_wipe_clientprint.patch`

### 2. Client HUD 本地化 fallback

在 `client\cstrike15\clientmode_csnormal.cpp`：

- 新增 `EnsureSurvivalHUDFallbackTokens()`；
- 在 `ClientModeCSNormal::Init()` 调用；
- 通过 `g_pVGuiLocalize->AddString()` 仅在官方 token 缺失时注册：

| token | fallback |
| --- | --- |
| `Survival_SquadWipePayout` | `小队全灭奖励：` |
| `Survival_SquadWipe` | `小队已被消灭` |
| `Survival_Respawn_Unavailable` | `无法重生` |

- 补丁：`work\src_backfill\v55_hud_localization_fallback.patch`
- 未修改资源层；Panorama fallback（V52-V54）保持独立。

## 二、构建与验证

- v143 server 构建：`SERVER_EXIT=0`，0 个 error。
  - 新 `server.dll`：13,146,112 字节，SHA-256
    `1eaad5f552528e82c2128f07bc81d785daa15540a7a1fca0ce6d257410457cbb`。
  - 上一版 `server.dll`（`c7b8a1e2...`）已备份为
    `csgo\bin\x64\server.dll.bak_preV55SquadWipePrint_20261215`。
  - 新 DLL 字符串：`#Survival_SquadWipePayout`=1、`#Survival_SquadWipe`=2。
- v143 client_panorama 构建：`CLIENT_EXIT=0`，0 个 error。
  - 新 `client_panorama.dll`：24,846,336 字节，SHA-256
    `320619f4d8b1ff697bd32ca5c04fd9f8927a80d35a2c6e41328e346c3708322e`。
  - 上一版 client（V49 `9a01bcd6...`）已备份为
    `csgo\bin\x64\client_panorama.dll.bak_preV55HUDTokenFallback_20261215`。
  - 客户端字符串计数（旧→新）：
    - `Survival_SquadWipePayout` 0→1；
    - `Survival_SquadWipe` 0→2；
    - `Survival_Respawn_Unavailable` 0→1。
- 本地 `de_dust2` 40 秒：
  - `Unable to localize`=0；
  - `Engine Error`=0、`Late precache`=0；
  - `Failed to load models` 保持 2、`PrecacheScriptSound` 保持 3；
  - `Original material not found`=0、`multiply defined`=1；
  - 白名单警告保持 13/13；未生成 csgo 崩溃事件。

## 三、边界

- 未实际进入 Danger Zone 并触发 squad wipe，因此 `ClientPrint` HUD 文字与
  `g_pVGuiLocalize` fallback 的显示未运行时确认。
- 2023 `#Survival_SquadWipePayout` 的发送函数（`FUN_103ca6e0`）未完全命名映射，
  本实现按现有 2019 `ClientPrint` 语义接入。
- 降级通知（`#Survival_Respawn_Unavailable`）仍只为 token fallback，未实现发送逻辑。
- 资源层未修改；目标仍未完成，保持 active。

## 四、产物

- `work\src_backfill\v55_squad_wipe_clientprint.patch`
- `work\src_backfill\v55_hud_localization_fallback.patch`
- `work\src_backfill\cs_gamerules_survival.cpp.origV55`
- `work\src_backfill\clientmode_csnormal.cpp.origV55`
- `work\x64test\v55_squad_wipe_print\server.dll`、`client_panorama.dll`
- `work\x64test\v55_squad_wipe_print\server_build.log`、`client_build.log`
- `work\x64test\v55_squad_wipe_print\client_console_v55_local_20261215.log`
- `work\x64test\v55_squad_wipe_print\v55_squad_wipe_print_evidence.txt`
