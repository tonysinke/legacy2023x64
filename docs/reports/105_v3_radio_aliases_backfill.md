# 105 · V3 `HandleRadioAliasCommands` 回填与 v143 server 构建/启动验证

- 日期：2026-12-15
- 关联：报告 95（V3 差异核对）、报告 103（v143 server 构建路线）、报告 104（当前 v143 构建环境）
- 状态：**V3 的 4 个 2023 radio 别名已回填到工作副本，server 工程以 VS2022/v143 重新编译成功；产物已通过 srcds `de_dust2` 启动冒烟。别名命令本身尚未进行实际玩家输入测试。**

## 一、本轮选择

报告 99 的 V7（`CItemCash::MyTouch`）、V8（`CSurvivalGameRules::OnPlayerKilled`）、V10（`CSWeaponDrop`）在进一步核对后都涉及结构性改动：

- V7 需要新增 `CItemCash` 的现金数量字段及生成现金方的设置逻辑；
- V8 有整段 control-flow 重构，不只是新增事件块；
- V10 的 healthshot 开头段有大量虚拟调用和物品/弹药 API 需要逐项映射。

为使本轮有可编译、可核对的源码增量，选择报告 95 已核验且相对自包含的 V3：2023 新增的 4 个 radio 别名。

## 二、源码改动

工作副本文件：`work\fullbuild\csgo_legacy\src\game\server\cstrike15\cs_player.cpp`

1. 新增 `RadioAliasSlot_t`，四个 slot 精确对应 2023 的 `0x1b`–`0x1e`：
   - `RADIO_ALIAS_SLOT_SORRY = 27`
   - `RADIO_ALIAS_SLOT_GO_A = 28`
   - `RADIO_ALIAS_SLOT_GO_B = 29`
   - `RADIO_ALIAS_SLOT_NEED_DROP = 30`
2. 在 `CCSPlayer::HandleMenu_Radio3` 的 switch 中增加四个 case：
   - 27：`Radio("Radio.Sorry", "#Cstrike_TitlesTXT_Sorry")`
   - 28：`Radio("Radio.GoA", "#Cstrike_TitlesTXT_Go_A")`
   - 29：`Radio("Radio.GoB", "#Cstrike_TitlesTXT_Go_B")`
   - 30：`Radio("Radio.NeedDrop", "#Cstrike_TitlesTXT_Need_drop")`
3. 在 `HandleRadioAliasCommands` 中增加四个别名映射，调用对应 slot：
   - `sorry` → 27
   - `go_a` → 28
   - `go_b` → 29
   - `needrop` → 30
4. `RadioEventName`/bot 表保持原状：2023 `server.dll` 只含原有 `EVENT_RADIO_*` 字符串，没有 `EVENT_RADIO_SORRY/GO_A/GO_B/NEED_DROP`；新别名使用 `RADIO_END` 之后的原始 slot，与原二进制一致。2023 反编译中的 `player_radio` 事件索引也正好是 0x1b–0x1e。

补丁与备份：

- 工作副本备份：`cs_player.cpp.preV3`
- 暂存修改：`work\src_backfill\cs_player.cpp`
- 补丁：`work\src_backfill\cs_player_v3.patch`（69 行）
- 补丁工具第一次去除了源文件的 UTF-8 BOM；已恢复 BOM、重新生成补丁并重新构建，最终补丁不再含首行 BOM 变化。

## 三、构建验证

- MSBuild 工程：`server_win64.vcxproj`，Release|x64，`PlatformToolset=v143`，SDK `10.0.19041.0`；禁用 VPC 预构建和部署后构建。
- `MSBUILD_EXIT=0`；日志确认 `cstrike15/cs_player.cpp` 被重新编译，最终服务器链接成功。
- 输出：`server.dll` **13,125,632 字节**，SHA-256
  `e22f1e02643aa048fcd2161c8ebeeda8cac4eff22f4ef7cc23d131949768e205`。
- 字符串核对：`Radio.Sorry`、`Radio.GoA`、`Radio.GoB`、`Radio.NeedDrop` 各 1 次；`#Cstrike_TitlesTXT_Need_drop` 1 次；V6/V9 的 `stomp_damage`/`sv_game_mode_flags` 仍在。
- 构建日志：`server_v143_build_v3.log`（59,952 字节，0 error；仅有既有 C4819 等 warning）。

## 四、运行时加载验证

- 将 V3 `server.dll` 放入测试运行，执行
  `srcds_x64.exe -console -game csgo -insecure -usercon +sv_lan 1 +map de_dust2`。
- 最终有效的 30 秒运行中进程存活，stdout 20,602 字节，SHA-256
  `8bb0c435a46c30a73d47bd07d2105a1d21ad4a0b03ebdfcccd1bcb01e5dd89f9`，
  与原始 server 基线逐字节一致；`Host_NewGame` 2 次、`Executing dedicated server config` 1 次。
- 该运行仍出现测试环境原有的 `CTextConsoleWin32::GetLine` 模态（窗口标题 `Engine Error`）；无 `-console` 模式会直接退出，因此不能作为冒烟方式。此前一次 `-console` 尝试在模态处提前停住，未进入地图；重试后成功，表明这是控制台输入模态的时机问题。
- 测试运行 `server.dll` 已恢复为原 SHA-256
  `9f6403f02d7dd794e1adac49e93160a428572ca42074102c6e998290bcc226b4`；无残留 srcds/csgo 进程。

## 五、边界与下一步

- 四个别名通过 `HandleMenu_Radio3` 走既有 radio 速率限制、`Radio()` 发送和 `player_radio` 事件路径；尚未由真实玩家键入 `sorry/go_a/go_b/needrop` 触发验证。
- 新别名的本地化标题依赖 2023 资源中的 `#Cstrike_TitlesTXT_*` 条目，未修改本地化资源。
- V3 改动只在工作副本；原始快照未修改，测试运行仍使用原版 server；当前测试运行客户端是报告 104 的重建客户端。
- 首批 V1/V2/V4/V5 及 V6 数值回退、V7/V8/V10 仍待处理；`panorama.dll`/pbin、其它 x64 模块和 C3 音频问题仍在。
- 下一步：用客户端实际按键/控制台发送四个别名验证 event/音效；继续回填 V7/V8/V10；或先处理带真实玩家路径的 V1–V5 简单项。

## 六、产物

- `work\src_backfill\cs_player.cpp`、`cs_player.cpp.orig`、`cs_player_v3.patch`
- `work\src_backfill\backfill_round5_v3.csv`
- `work\x64test\server_relink\v3build\server.dll`、`server.pdb`
- `work\x64test\server_relink\v3build\server_v143_build_v3.log`
- `work\x64test\server_relink\v3build\srcds_v3_stdout.log`
- `work\x64test\server_relink\v3build\v3build_evidence.csv`
