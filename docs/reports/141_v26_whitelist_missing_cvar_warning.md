# 141 · V26 候选：`CMultiplayRules` 输出缺失白名单 cvar 警告

- 日期：2026-12-15
- 关联：报告 99（候选质量审计）、V11+ 候选重基线
- 状态：**已与 2023 对齐：`bspconvar_whitelist.txt` 中存在但当前源码未定义的 cvar 会输出 `Warning`。**

## 一、候选与证据

- 候选：2023 `0x102e3610`（661 字节），2019 `0x1062f200`（496 字节），
  `A_unique_string`；缺失字符串
  `%s - missing cvar specified in bspconvar_whitelist.txt\n`。
- 2023 反编译在 `CMultiplayRules::CMultiplayRules` 读取
  `bspconvar_whitelist.txt` 时，对每个条目查找 cvar：
  - 找不到时 `Warning("%s - missing cvar specified in bspconvar_whitelist.txt\n", name)`；
  - 找到时继续原有的默认值处理与 `Msg`。
- 当前源码在 `ConVarRef::IsValid()` 为 false 时静默跳过，不输出任何警告。

## 二、改动

修改 `src\game\shared\multiplay_gamerules.cpp`：

```cpp
if ( convar.IsValid() )
{
    convar.SetValue( convar.GetDefault() );
    Msg( "%s - %s\n", szConVarName, convar.GetDefault() );
}
else
{
    Warning( "%s - missing cvar specified in bspconvar_whitelist.txt\n", szConVarName );
}
```

补丁：`work\src_backfill\v26_whitelist_missing_cvar_warning.patch`

## 三、构建与验证

- v143 server 构建成功：`SERVER_EXIT=0`，0 个 error；`multiplay_gamerules.cpp` 重编。
- 新 `server.dll`：13,131,776 字节，SHA-256
  `31b5c74e9a0e72537b0d696c67f28d9090a3331ad61bc7f93533c77b20d72bcb`。
- 上一版 `server.dll`（`60d12e57...`）已备份为
  `csgo\bin\x64\server.dll.bak_preV26Whitelist_20261215`。
- DLL 字符串计数：`missing cvar specified in bspconvar_whitelist` 旧=0 → 新=1。
- 本地 `de_dust2` 40 秒进图存活；`Engine Error`=0、`Late precache`=0；
  `Failed to load models` 保持 2；`PrecacheScriptSound` 保持 3（报告 133 的
  `Survival.VO.Taunt4a` 数据缺口）。
- **新日志**：本地白名单触发 59 条警告（57 个唯一 cvar），例如
  `mp_bot_ai_bt`、`mp_coopmission_dz`、`cash_team_bonus_shorthanded`、
  `mp_technical_timeout_*`、`mp_retake_*`、`mp_guardian_*` 等。
  完整列表见 `work\x64test\v26_whitelist\missing_cvars_unique.txt` 与证据文件。

## 四、边界/后续

- 该警告与 2023 源码一致，但暴露了当前 2019 源码尚未实现的 57 个 2023 cvar；
  它不改变 gameplay，仅增加启动日志噪声。是否保留采用“源码对齐优先”的当前策略。
- 后续可补齐这些 cvar/对应 2023 功能（bot AI、Guardian、Retake、技术暂停等），
  或在不改变源码语义的前提下另行处理日志噪声；本轮未修改白名单数据。
- 官方安装、VPK、`vmtcache.txt` 未改；无残留游戏进程。
- 目标“23版x64源码层补齐”仍未完成，保持 active。

## 五、产物

- `work\src_backfill\v26_whitelist_missing_cvar_warning.patch`
- `work\src_backfill\multiplay_gamerules.cpp.origV26`
- `work\x64test\v26_whitelist\server.dll`、`server.pdb`、`server_build.log`
- `work\x64test\v26_whitelist\client_console_v26_local_20261215.log`
- `work\x64test\v26_whitelist\missing_cvars_unique.txt`
- `work\x64test\v26_whitelist\v26_whitelist_evidence.txt`
