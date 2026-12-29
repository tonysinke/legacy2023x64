# 167 · V52 候选：Panorama 缺失 UI token 的源码级本地化兜底

- 日期：2026-12-15
- 关联：报告 164/166、`work\x64test\v52_localization`
- 状态：**已修复 26 个缺失 UI token / 36 条 `Unable to localize`：在 Panorama 的 `CLocalization::PchFindToken` 缺失分支加入内建中文 fallback；官方 token 存在时仍优先使用官方文本。**

## 一、根因与调查

- 当前客户端日志每次 `de_dust2` 启动有 **36 条** `**** Unable to localize '#...'`，涉及 26 个唯一 token：
  - `matchdraft_phase_action_wait`；
  - 7 个 `DemoPlayback_*`；
  - `Panorama_CSGO_Spray_Cursor_Hint`；
  - `link_to_steam_support`、`GenericConfirmText_Label`、`legacy_support_text_title/desc`；
  - 13 个 `Scoreboard_*`。
- 官方 `csgo_english.txt`（实际 `Language "schinese"`）与 `csgo_schinese.txt` 均不含这些 key。
- 尝试过的无效路径：
  - extra-pak `csgo\custom\olezenfix\resource\csgo_english.txt` 及 `csgo_schinese.txt` 覆盖：日志仍 36 条，未进入 localization 加载路径；覆盖文件已移到 `work\localization\unused_custom_overlay`。
  - client 侧 `g_pVGuiLocalize->AddString` 兜底：日志仍 36 条；Panorama 使用独立的 `src\panorama\localization\localize.cpp` 表，因此该改动已还原，client DLL 恢复为 V49（`9a01bcd6...`）。
- 真正告警位置：`src\panorama\localization\localize.cpp` 的
  `CLocalization::PchFindToken`，token 不在
  `m_mapLocalizationStrings` 时打印 `**** Unable to localize`。

## 二、源码改动

修改 `src\panorama\localization\localize.cpp`：

- 新增 `GetMissingPanoramaLocalizationFallback( pchToken )`，内置 26 个 token → 中文文本；
- 在 `CLocalization::PchFindToken` 的 missing-token 分支，在打印警告前查询 fallback：

```cpp
const char *pchFallback = GetMissingPanoramaLocalizationFallback( pchToken );
if ( pchFallback )
{
    return CreateSimpleLocalizedString( pPanel, pchFallback, ccMax,
        eTrunkStyle, eTransformStyle, eEscapeStyle, true, pchToken, false );
}
```

- fallback 文本用 UTF-8 字节转义写入源码，避免源文件编码问题；
- 只在官方 token 查找失败时生效；官方语言文件补齐 token 后仍使用官方文本；
- 未修改官方 localization 文件或 VPK。

补丁：`work\src_backfill\v52_panorama_localization_fallbacks.patch`

## 三、构建与验证

- v143 `panorama_win64.vcxproj` 构建成功：`PANORAMA_EXIT=0`，0 个 error；
  `localize.cpp` 重编。
- 新 `panorama.dll`：3,100,672 字节，SHA-256
  `8695af3b1229ddf52d968bcc2a0a4f26fd3e8076b522375cd6dceb49df2cc554`。
- 上一版 `panorama.dll`（`37375682...`）已备份为
  `bin\x64\panorama.dll.bak_preV52LocalizationFallback_20261215`。
- client_panorama 保持 V49（`9a01bcd6...`）；server 保持 V51（`9f5b3ad2...`）；materialsystem 保持 V48（`b96173ea...`）。
- 本地 `de_dust2` 40 秒：
  - `Unable to localize` **36 → 0**；
  - `Engine Error`=0、`Late precache`=0；
  - `Failed to load models` 保持 2、`PrecacheScriptSound` 保持 3；
  - `Original material not found`=0、`multiply defined`=1；
  - 白名单警告保持 13/13；无 csgo 崩溃事件。

## 四、边界

- fallback 为**内建中文兼容文本**，不是官方 localization 数据；官方所有语言文件都缺少这些 key，
  因此当前无法从官方文件取得这些文本。
- 仅覆盖本次日志中的 26 个 token；未做逐面板视觉检查，验证依据为日志警告消失与返回 fallback 字符串。
- 未修复 legacy VGUI/material 的其它非本地化警告（如仍存在的模型/sound script 数据警告）；
  材质 `multiply defined` 已由 V48 降至真实重复 1 条。
- 目标“23版x64源码层完全补齐”仍未完成，保持 active。

## 五、产物

- `work\src_backfill\v52_panorama_localization_fallbacks.patch`
- `work\src_backfill\panorama_localize.cpp.origV52`
- `work\localization\unused_custom_overlay\`（失败的 extra-pak 覆盖尝试）
- `work\x64test\v52_localization\panorama.dll`、`panorama_build.log`
- `work\x64test\v52_localization\client_console_v52_panorama_20261215.log`
- `work\x64test\v52_localization\v52_localization_evidence.txt`
