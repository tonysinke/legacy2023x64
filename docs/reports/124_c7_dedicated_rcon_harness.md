# 124 · C7 专用服务器与客户端 RCON 测试通道建立

- 日期：2026-12-15
- 关联：报告 119（监听服务器 RCON 不可用）、报告 120（C10）、报告 123（Olezen 材质）
- 状态：**已建立可用的 srcds 专用服务器 + 客户端 RCON 测试通道；客户端成功连接，服务器 RCON 连续两次换图期间客户端保持 active，客户端 RCON `quit` 后退出码 0，C7 的命令过多/换图后退出崩溃未复现。**

## 一、专用服务器与 RCON 的关键条件

- 启动参数必须包含 `-game csgo`；缺少时 srcds 以退出码 1 静默退出。
- **不能重定向 srcds 的 stdout**。重定向运行会停在 `CTextConsoleWin32::GetLine: !GetNumberOfConsoleInputEvents`，RCON TCP 已监听但认证无响应；保留真实控制台窗口后 RCON 恢复正常。
- 在 `-ip 127.0.0.1`、`-usercon`、`+rcon_password ...`、`+hostport 27016` 下，RCON 认证成功；`status` 显示 `type: community dedicated`。
- `src\dedicated\sys_windows.cpp` 硬编码加载 `engine.dll`；`engine_ds.dll` 工程虽存在但生成的 vcxproj 未定义 `DEDICATED`，srcds 实测也未加载它。此前“srcds 使用 engine.dll”的疑点确认，engine_ds 不是本测试通道的阻塞原因。

## 二、同机专用服务器与客户端的端口冲突

- 服务器默认占用 `27016`（SV）和 `27005`（CL，服务器自身的客户端侧套接字）；客户端需要独立的客户端端口。
- **失败配置一**：服务器在 `27015`、客户端使用默认端口时，两次 `+connect` 均在约 14–15 秒以 `-1073741819`/`0xC0000005` 退出。WER 两次均为 BEX64、`StackHash_5b2f`、异常码 `c0000005`、故障模块 unknown（19:21:02 和 19:21:33）。
- **失败配置二**：服务器在 `27016`、客户端未指定 `clientport` 或指定 `clientport 27005` 时，客户端未崩溃但 30 次 UDP 连接重试全部失败；客户端日志显示 `Sending connect ... via UDP` 后无服务器响应。
- **成功配置**：服务器 `27016`，客户端 `+clientport 27020`；此时 `status` 显示玩家 `FJH_03` 已连接，地址 `127.0.0.1:27020`。本次成功运行时 `sv_lan` 已通过 RCON 设为 0，尚不能单独判定 `sv_lan` 是否必要。
- 该 0xC0000005 与 C10 同样表现为 BEX64/unknown，但本轮未取得崩溃栈，不能据此断言两者同源；需要在端口隔离配置下继续复测并获取 dump。

## 三、可用测试命令

专用服务器（保留真实控制台窗口，不重定向 stdout）：

```text
srcds_x64.exe -console -game csgo -dedicated -insecure -novid -nohltv -usercon -log -ip 127.0.0.1 +sv_lan 1 +sv_pure 0 +rcon_password <server_pw> +hostport 27016 +map de_dust2
```

测试中随后通过 RCON 设置 `sv_lan 0`。

客户端（唯一客户端端口 + 客户端 RCON）：

```text
csgo_win64.exe -console -condebug -insecure -novid -worldwide -d3d9ex -windowed -noborder -w 1280 -h 720 -usercon +rcon_password <client_pw> +clientport 27020 -ip 127.0.0.1 +connect 127.0.0.1:27016
```

- 服务器 RCON：`127.0.0.1:27016`；客户端 RCON：`127.0.0.1:27015`。
- 工具：`scripts\c7_rcon.py`，支持认证、重试和单连接多命令。
- `ent_fire` 由 RCON 调用时因 `UTIL_GetCommandClient()` 不是玩家而直接返回，无法用 `ent_fire point_clientcommand` 驱动客户端；客户端 RCON 可以直接执行客户端命令。

## 四、验证结果

- 客户端连接：日志含 `Connected to 127.0.0.1:27016`；服务器 `status` 显示 1 human、玩家 active、地址 `127.0.0.1:27020`。
- 连续换图：服务器 RCON 依次 `changelevel de_dust2`、`changelevel de_inferno`，间隔 20 秒；两次后玩家仍 active、时间和连接保持，客户端进程存活。最终客户端日志记录 `Map: de_inferno`、`Map: de_dust2`、`Map: de_inferno`（初始图 + 两次换图）。
- 客户端退出：通过客户端 RCON 执行 `quit`；后台启动脚本记录 `exited code=0`。客户端日志 51,647 字节/793 行：
  - `Too many commands` 0、`Engine Error` 0、`Retrying` 0、`disconnect` 0；
  - 末尾为正常 `NET_Shutdown`/`NET_CloseAllSockets` 清理；
  - 同时段没有 `csgo_win64` WER 崩溃事件。
- 验证结束后无残留 `csgo_win64`/`srcds_x64`/`excwatch` 进程；官方 `vmtcache.txt` 仍为 `289099...`。

## 五、C7 结论与剩余工作

- 本轮的 RCON 换图和客户端 `quit` 均未复现 C7 的“向服务器发送命令过多”或换图后退出 0xC0000005；这与原问题可能在真实 UI 点击换图/退出时触发有关。
- 下一步需要在真实 UI（或大量客户端命令压力）下重复换图并退出，并同时保留服务器控制台日志/网络抓包；如再出现换图后退出崩溃，可复用本报告的成功配置和客户端 RCON 退出方式定位。
- C10 的间歇启动崩溃仍未解决；本轮发现的同机端口冲突 0xC0000005 应作为 C10 的候选触发条件继续验证。
- 目标“23版x64全面补齐”尚未完成，保持 active。

## 六、产物

- `scripts\c7_rcon.py`
- `work\x64test\c7_dedicated\c7_dedicated_summary.txt`
- `work\x64test\c7_dedicated\client_console_final_clean_quit_20261215.log`
- `work\x64test\c7_dedicated\launch_progress_final_clean_quit_20261215.log`
- `work\x64test\c7_dedicated\exception_watch_connect_20261215.log`
- `work\x64test\c7_dedicated\c7_dedicated_evidence.csv`
