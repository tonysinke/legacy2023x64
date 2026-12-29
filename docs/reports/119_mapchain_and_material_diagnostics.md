# 119 · 连续换图复现探针与 2023 材质/VPK 大小写诊断

- 日期：2026-12-15
- 关联：报告 115/118（C7 探针）、报告 116/117/118（材质/VMT）、报告 118（materialsystem 重建）
- 状态：**诊断轮，未发布新的运行二进制。C7 的连续换图断开/退出崩溃仍未复现；定位到两类新的具体兼容问题（2023 运行时 sticker 材质重复变量、M4A4 的 `Olezen` 大小写敏感 VPK 查找），均未修复。**

## 一、C7 复现探针

### 已有可用方法

- `+exec` 配置链中的多条 `map` 命令可以无键鼠顺序加载地图。两图链（`de_dust2`、`de_inferno`）运行 45s 仍存活，日志 `Host_NewGame`=2，末图 `de_inferno`。
- `cfg/<map>.cfg` **不会**被执行：临时创建 `de_dust2.cfg` 仅含 `echo ROUND28_MAPCFG_TEST`，启动 `de_dust2` 后标记 0；实际只执行 `game.cfg`、`gamemode_casual.cfg`、`listenserver.cfg`、`gamemode_casual_server.cfg`。
- 2019 源码中未找到 `wait` 命令实现，只有 `sv_allow_wait_command` cvar 及其 extern；因此不能靠配置中的 `wait` 延迟 `quit`。
- 监听服务器带 `-usercon +rcon_password` 启动后，127.0.0.1:27015 RCON 连接被拒绝；该方式不能用于向本地换图后的客户端注入 `quit`。

### 仍未复现

- 配置末尾带 `quit` 会在进图前以退出码 0 退出，不能作为换图后退出复现。
- 三图链运行 70s 后，`CloseMainWindow()` 返回 true，但 30s 内进程未退出，随后被强制结束；无崩溃转储，日志中无 `Ignoring command`/`too many commands`。
- 结论：配置链本身可复用；要在正常退出路径上复现异常，下一步需要专用 `srcds` 与客户端连接后通过 RCON/`point_clientcommand` 发送退出，或真实 UI 操作。
- 探针 cfg、日志与 RCON 脚本：`work\x64test\mapchange_probe2`、`work\x64test\mapchange_probe3`。

## 二、剩余材质/资源告警分类

以报告 118 的 `de_dust2` 日志（42,925 字节/805 行）为样本：

- 65 条 `Error! Variable ... is multiply defined`：
  - 64 条来自运行时 sticker 材质（`blue_gem_glitter_44268_1st/3rd`、`snow_glitter_44268_1st/3rd`），变量为 `$flags`、`$flags_defined`、`$flags2`、`$flags_defined2`；
  - 另 1 条来自 `tm_jungle_raider_body_varianta` 的 `$phongboost`。
  - 这些 sticker 材质名不在官方 VPK 文件列表中，说明由运行时生成；源码中 `cmaterial.cpp:1388/1406` 对重复变量打 Warning 并使用先定义值。未确认是生成代码重复写入还是 2023 数据语义变化，暂未修改。
- 32 条 `Invalid blend mode (0) using pan_dx 0`：源码在 `src\materialsystem\stdshaders\panorama_cshader.cpp:113` 与 `panoramafancy_cshader.cpp:108`，属于 `stdshader_dx9_win64.vcxproj`，当前走默认 SrcAlpha 混合分支。非 2019 materialsystem 本体，暂未构建/修改该模块。
- 5 条 `Failed to CRC sprites/...`、若干旧 VGUI store 材质缺失、本地化 36 条等仍存在。
- 9 个 `Unknown command` 中，`cl_thirdperson`、`weapon_accuracy_logging`、`tr_completed_training`、`tr_best_course_time`、`cl_teamid_min/max` 在 2019 源码中已有定义（多数在 `shared`/`client`，日志发生时可能早于模块加载）；真正未在 2019 源码找到的是 `cl_teamid_overhead`、`sv_max_allowed_developer`、`cash_team_bonus_shorthanded`。
- 3 条 `CUserMessages Unknown msg type 27/29`（27 一次、29 两次）仍未绑定。

## 三、M4A4 `Olezen` 大小写/缺失材质

- 日志：
  - `weapons\v_rif_m4a1.mdl : material "models/weapons/olezen/m4a4/m4a4" not found.`
  - `... "models/weapons/olezen/m4a4/5" not found.`
  - `... "models/weapons/olezen/m4a4/m4a4_sil" not found.`
  - 另出现一次 `Original material not found! Name: rif_m4a1`（来自 `econ_item_view.cpp:2050/2570`）。
- 官方 `pak01_dir.vpk` 实际只有：
  - `materials/models/weapons/Olezen/m4a4/m4a4_sil.vmt`
  - `materials/models/weapons/Olezen/m4a4/m4a4_sil_{d,exp,n}.vtf`
  - 以及 `models/weapons/v_rif_m4a1.{mdl,vvd,dx90.vtx,ani}` 等模型文件。
  - 官方 VPK 中 **没有** `olezen/m4a4/m4a4.vmt` 和 `olezen/m4a4/5.vmt`；`m4a4_sil` 存在但目录首字母为大写 `Olezen`，模型请求的是全小写 `olezen`。
- 2019 VPK 查找是大小写敏感的：
  - `src\vpklib\packedstore.cpp:162/166` 使用 `FindNamedNodeCaseSensitive` 查扩展名和目录；
  - 同文件 178 行用 `V_strcmp` 查文件名；
  - `filesystem_stdio_win64.vcxproj` 链接受保护的预编译 `src\lib\public\x64\vpklib.lib`，不能按项目规则重编 `src/lib` 预编译库。
- 官方 2023 `client.dll` 字符串差分仍含 `Original material not found! Name: %s`，因此该路径并非 2019 移植独有，暂不能据日志断定是移植缺陷。若修复大小写查找，最多解决 `m4a4_sil` 一项，`m4a4` 与 `5` 仍需确认是否为运行时替代材质。
- 本轮未改代码；后续需设计不改 `src/lib` 的兼容方案（例如在允许修改的 filesystem/materialsystem 源码层做受控大小写回退或材质映射），并验证两个真正缺失路径的用途。

## 四、边界与下一步

- 本轮无运行二进制改动；测试运行的 `materialsystem.dll`（`791bdf0a...`）、`client_panorama.dll`（`affde480...`）、`server.dll`（`6b510e37...`）与官方 `vmtcache.txt`（`289099...`）均保持报告 118 状态。
- C7 仍需真实 UI 或专用服务器+客户端 RCON/`point_clientcommand` 复现；材质重复变量需检查 sticker 材质生成/合并路径；VPK 大小写兼容受 `src/lib` 预编译约束。
- 目标“23版x64全面补齐”尚未完成，保持 active。

## 五、产物

- `work\x64test\mapchange_probe2\`、`work\x64test\mapchange_probe3\`（cfg、日志、RCON 脚本、`round28_diagnostic_summary.txt`）
- `work\x64test\round28_olezen_vpk_entries.txt`（官方 VPK 的 Olezen/模型条目摘录）
- 完整 VPK 条目列表：`%TEMP%\csgo2019_work\official_pak01_list.txt`（135,623 行）
