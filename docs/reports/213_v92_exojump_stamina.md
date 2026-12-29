# 213 · V92：ExoJump 跳跃/落地体力消耗 cvar

- 日期：2026-12-16
- 关联：报告 204–211（ExoJump 行为/实体）
- 状态：**新增 `sv_exostaminajumpcost`/`sv_exostaminalandcost`；`CCSGameMovement::OnJump`/`OnLand` 对 ExoJump 玩家改用这两个 cvar。**

## 2023 依据

- 2023 体力修改函数 `0x103FD6C0`（跳）与 `0x103FD910`（落）根据玩家
  `m_bHasExoJump`（player+0x15F2）在普通/Exo 体力 cvar 间选择：普通 `sv_staminajumpcost`/`sv_staminalandcost`，
  Exo 使用 `sv_exostaminajumpcost`（default `.040`）与 `sv_exostaminalandcost`（default `.015`）；
- 两个 Exo cvar flags 为 `REPLICATED|RELEASE`，帮助文本分别为
  “Stamina penalty for jumping with exo legs”“Stamina penalty for landing with exo legs”。

## 改动

- `cs_gamemovement.cpp`：注册两个 Exo 体力 cvar；
- `OnJump`/`OnLand` 依据 `m_pCSPlayer->HasExoJump()` 选择普通或 Exo 体力消耗。

补丁：`work\src_backfill\v92_v4_exojump_stamina.patch`。

## 验证

- v143 server/client_panorama 构建均 `MSBUILD_EXIT=0`。
- 新 `server.dll`：13,167,616 字节，SHA-256
  `7b138999a975808dc30bfb01436798ac2b4bcad229c7a5c739b5d7bbb077d45c`；
- 新 `client_panorama.dll`：24,854,016 字节，SHA-256
  `aa6765353529ae665757bf8b5084cba0e70c0db7a78deeb84ef3a75d8246335c`。
- 本地 `de_dust2` 40 秒存活；`Host_NewGame`=2、`Engine Error`=0、`Unable to localize`=0；
  `PrecacheScriptSound`=3、`Failed to load models`=2、`multiply defined`=1、
  `Too many proxies`=0。

## 边界

- 只接入基础 Exo/普通体力消耗选择；2023 落地函数中特定姿态/状态的额外倍率（`DAT_10989A04`）尚未复现；
- 未做实际 ExoJump 跳跃/落地体力数值验证。
