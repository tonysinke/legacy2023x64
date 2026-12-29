# 116 · BotProfile `Rank` 属性解析（2023 BotProfile.db 兼容）

- 日期：2026-12-15
- 关联：报告 115（PNG 兼容修复）、`PROGRESS.md` 的 2023 数据兼容工作
- 状态：**已补齐 `Rank` 数据模型与解析：2023 `BotProfile.db` 的 8 个技能模板（Elite/Expert/VeryHard/Hard/Tough 等，值 1800/1600/1400/1300/1100/1000/850/600）不再触发未知属性告警；`server.dll` 已重建部署。`Rank` 的 2023 玩法消费逻辑（如按 rank 选择 bot）尚未对照实现/验证。**

## 一、问题

- 2023 版 `csgo\botprofile.db` 在 8 个技能模板中包含 `Rank = <数值>`；2019 版 `bot_profile.cpp` 的属性解析链没有 `Rank` 分支，加载时产生 8 条：
  `Error parsing BotProfile.db - unknown attribute 'Rank'`
- 这些模板被具体 bot profile 继承，因此除了消除告警，还需要让 `Rank` 能经过继承/克隆传给实际 profile。

## 二、源码修改

补丁：`work\src_backfill\bot_profile_rank.patch`（原始文件备份在临时工作目录）。

- `src\game\shared\cstrike15\bot\bot_profile.h`
  - 新增 `int m_iRank` 字段（构造默认 `0`）与 `int GetRank() const` 访问器。
  - `BotProfile::Inherit` 中按 `parent` 与 `baseline` 比较复制 `m_iRank`，使模板的 Rank 传递给继承 profile。
- `src\game\shared\cstrike15\bot\bot_profile.cpp`
  - 属性解析在 `Cost` 分支后新增：
    ```cpp
    else if ( !stricmp( "Rank", attributeName ) )
    {
        profile->m_iRank = atoi( token );
    }
    ```
  - `BotProfile::Clone` 复制 `m_iRank`。

## 三、构建与部署

- `bot_profile.cpp/.h` 只在 `server_win64.vcxproj` 编译；本轮只重建 server（未改 client）。
- 构建：VS2022/v143 `Release|x64`，`SERVER_EXIT=0`；日志确认 `bot_profile.cpp` 重新编译并链接。
- `server.dll`：13,125,632 字节，SHA-256
  `6b510e3774174f5b71f925fa6c1f31d4dc764c7092bbdf8321b4d9880cdf1ba`
- 测试运行旧 server（PNG 修复版 `3d33a879...`）已备份为
  `csgo\bin\x64\server.dll.bak_preBotProfileRank_20261215`；新 server 已部署。

## 四、验证

- **本地 `de_dust2` 40s**：进程存活，加载新 `server.dll`；`Error parsing BotProfile.db` 0、Rank 未知属性 0（修复前 8）、`Host_NewGame` 2、`de_dust2` 8、`Engine Error` 0、`PNG load error` 0、`Unable to localize` 36、phonon 1；日志 43,205 字节/797 行。
- **`srcds` 不重定向 stdout、30s**：进程存活；`csgo\console.log` 19,149 字节，`Host_NewGame` 2、Rank 未知属性 0。日志在进程运行时被独占，停止后读取确认已进入地图。
- **`srcds` 重定向 stdout 25s**：新 server 两次均停在既有 `CTextConsoleWin32::GetLine: !GetNumberOfConsoleInputEvents` 模态（stdout 3,011 字节、未进图）；用旧 server 对照同样停在 3,011 字节/未进图，确认是环境控制台模态而非本次 server 回归。探针结束后已恢复新 server。
- 验证后无残留 `csgo_win64`/`srcds_x64` 进程。

## 五、其他调查（本轮未修复）

- **usermessage 29**：已确认枚举为 `CS_UM_StopSpectatorMode`。服务器 `CBasePlayer::StopObserverMode` 会发送该消息；2019 客户端源中没有对应 `IUserMessageBinder`，因此出现
  `CUserMessages::DispatchUserMessage: Unknown msg type 29`。暂未改动，需确认 2023 客户端是否/如何处理该消息。
- **`knife_skeleton.vmt`**：官方 VPK 中存在该文件，直接解析目录得到 564 字节、合法 KeyValues 文本（`vertexlitgeneric`，含 `$phong*` 参数），测试运行没有松散覆盖；但 materialsystem 仍报 `Couldn't load VMT keyvalues`。更像是 2019 materialsystem 对 2023 VMT 参数/条件的兼容差距，而非缺文件或 KV3，本轮未修复。

## 六、边界与下一步

- 本轮只完成 `Rank` 的数据读取、继承与克隆；Rank 在 2023 中的实际使用（bot 选择/匹配等）尚未对照实现，不能据此认为 bot 行为已与 2023 完全一致。
- 仍需处理：连续换图命令过多/退出异常、Retakes/新盾服务端玩法、DeepStats、VPhysics-Jolt、VPK v1 偏移、真实 NVAPI/Steam Audio、本地化（14/36）、材质/VMT 兼容、`CS_UM_StopSpectatorMode` 等。
- 目标“23版x64全面补齐”尚未达到，保持 active。

## 七、产物

- `work\src_backfill\bot_profile_rank.patch`
- `work\x64test\botprofilebuild\server.dll`
- `work\x64test\botprofilebuild\build_server.log`
- `work\x64test\botprofilebuild\console_dedust2_after_botrank_20261215.log`
- `work\x64test\botprofilebuild\srcds_botrank_noredirect_console.log`
- `work\x64test\botprofilebuild\srcds_botrank_attempt1.log`、`srcds_botrank_attempt2.log`、`srcds_oldserver_control.log`
- `work\x64test\botprofilebuild\round24_botprofile_rank_summary.txt`、`botprofilebuild_evidence.csv`
