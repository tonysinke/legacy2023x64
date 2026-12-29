# 136 · V20 候选：`CCSBotManager::OnServerShutdown` 检查 `SaveToFile` 失败

- 日期：2026-12-15
- 关联：报告 99（候选质量审计）、V11+ 候选重基线
- 状态：**已补 `SaveToFile` 返回值检查与失败 `DevMsg`。**

## 一、候选与证据

- 候选：2023 `0x104ec260`（362 字节），2019 `0x1046afd0`（240 字节），
  `A_unique_string`；新增字符串
  `KeyValues::SaveToFile: couldn't open file "%s" in path "%s".`。
- 2023 反编译在 listenserver 关闭时手动打开/写入 `ServerConfig.vdf`，
  打开失败时输出上述 `DevMsg`。
- 当前 `CCSBotManager::OnServerShutdown` 直接调用
  `data->SaveToFile( filesystem, "ServerConfig.vdf", "GAME" );`，
  忽略返回的 `bool`，也不会输出该错误。

## 二、改动

修改 `src\game\server\cstrike15\bot\cs_bot_manager.cpp`：

```cpp
if ( !data->SaveToFile( filesystem, "ServerConfig.vdf", "GAME" ) )
{
    DevMsg( "KeyValues::SaveToFile: couldn't open file \"%s\" in path \"%s\".\n",
            "ServerConfig.vdf", "GAME" );
}
```

补丁：`work\src_backfill\v20_bot_savetofile.patch`

## 三、构建与验证

- v143 server 构建成功：`SERVER_EXIT=0`，0 个 error；`cs_bot_manager.cpp` 重编。
- 新 `server.dll`：13,131,264 字节，SHA-256
  `46b68d25f5576e48b863a60cdc948fc232557b22aeede2e32055acd30677ee0b`。
- 上一版 `server.dll`（`f6a39e10...`）已备份为
  `csgo\bin\x64\server.dll.bak_preV20SaveToFile_20261215`。
- 字符串计数：该错误字符串旧 DLL=1、新 DLL=1（旧 DLL 其他调用点已包含），
  不能作为 0→1 证据；验证依据为 2023 反编译、源码改动与构建。
- 本地 `de_dust2` 40 秒进图存活；`Engine Error`=0、`Late precache`=0；
  `Failed to load models` 保持 2；`PrecacheScriptSound` 保持 3（报告 133 的
  `Survival.VO.Taunt4a` 数据缺口）；日志未出现 `KeyValues::SaveToFile`。

## 四、边界

- 未实际触发 listenserver 关闭时的 `OnServerShutdown` 保存路径；
  失败分支（文件无法打开）也未运行时模拟。
- 2023 的手动打开/写入实现未逐行移植；当前通过检查 `SaveToFile` 返回值覆盖失败语义，
  未改变成功路径。
- 官方安装、VPK、`vmtcache.txt` 未改；无残留游戏进程。
- 目标“23版x64源码层补齐”仍未完成，保持 active。

## 五、产物

- `work\src_backfill\v20_bot_savetofile.patch`
- `work\src_backfill\cs_bot_manager.cpp.origV20`
- `work\x64test\v20_bot_save\server.dll`、`server.pdb`、`server_build.log`
- `work\x64test\v20_bot_save\client_console_v20_local_20261215.log`
- `work\x64test\v20_bot_save\v20_bot_save_evidence.txt`
