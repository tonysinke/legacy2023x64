# 135 · V19 候选：`CProPlayerData::BInitFromKeyValues` 增加 DOB 校验与解析

- 日期：2026-12-15
- 关联：报告 99（候选质量审计）、V11+ 候选重基线
- 状态：**已加入 `dob` 存在性校验，并将日期解析结果写入 `m_rtDOB`。**

## 一、候选与证据

- 候选：2023 `0x105dfcd0`（707 字节），2019 `0x10680fb0`（528 字节），
  `B_multi_anchor`；缺失字符串 `Pro-player entry '%s' has no dob defined`。
- 当前 `CProPlayerData` 类已有 `RTime32 m_rtDOB` 字段和 `GetDOB()`，但
  `CProPlayerData::BInitFromKeyValues` 完全没有读取 `"dob"` 或赋值 `m_rtDOB`。
- 2023 反编译在 geo 校验后读取 `"dob"`：
  - 缺失/空字符串时记录 `Pro-player entry '%s' has no dob defined` 并失败；
  - 存在时调用日期解析 helper（`0x1068d370`）把 YYYY-MM-DD[ T]HH:MM:SS
    解析成时间戳并保存。

## 二、实现

修改文件：`src\game\shared\econ\econ_item_schema.cpp`

- 增加 `#include <time.h>`。
- 新增静态 helper `ParseProPlayerDOB( const char * )`：
  - 支持 `YYYY-MM-DD`、`YYYYMMDD`，以及可选 ` T`/空格后的 `HH:MM:SS`；
  - 使用 `struct tm` + `_mkgmtime`（Windows）/`timegm` 转为 UTC 时间戳；
  - 非法格式或无效月份/日期返回 0。
- 在 `CProPlayerData::BInitFromKeyValues` 的 `m_sGeo` 赋值后增加：
  - `pDef->GetString("dob")` 校验，缺失时 `SCHEMA_INIT_CHECK` + `Assert` + `return false`；
  - 存在时 `m_rtDOB = ParseProPlayerDOB(szDob)`。

补丁：`work\src_backfill\v19_proplayer_dob.patch`

## 三、构建与验证

- v143 server 构建成功：`SERVER_EXIT=0`，构建日志 0 个 error；`econ_item_schema.cpp` 重编。
- 新 `server.dll`：13,131,264 字节，SHA-256
  `f6a39e10199729ad28c21e1e797c2b3529bb35ac5cf49f1351e6b68943b1838d`。
- 上一版 `server.dll`（`aeed6ab2...`）已备份为
  `csgo\bin\x64\server.dll.bak_preV19DOB_20261215`。
- 字符串计数：旧 DLL `has no dob defined`=0 → 新 DLL=1。
- 独立 C++ 单元测试（`work\x64test\v19_dob\dob_test.cpp`）：
  - `2019-05-17` → 1558051200（与 Python UTC 预期一致）；
  - `2019-05-17 12:34:56` → 1558096496；
  - `20190517` → 1558051200；
  - `bad`、`2019-13-40`、空串 → 0。
- 本地 `de_dust2` 40 秒进图存活；`Engine Error`=0、`Late precache`=0；
  `Failed to load models` 保持 2；`PrecacheScriptSound` 保持 3（仍为报告 133 的
  `Survival.VO.Taunt4a` 本地数据缺口）；日志未出现 `has no dob defined`、
  `Pro-player` 或 `dob` 告警。

## 四、边界

- 日期解析是对 2023 helper 的近似实现；特别格式（例如其他分隔符、极端时间字段）
  未逐一对照 2023 二进制。当前支持的格式已覆盖常见 ISO/紧凑写法。
- `m_rtDOB` 的下游消费者未在本树中发现，运行时值的影响未验证；
  本地数据加载未出现缺失 dob 告警。
- 若某份数据缺少 pro-player 的 `dob`，按 2023 行为该条目会被拒绝并记录错误；
  本次测试数据没有触发该情况。
- 官方安装、VPK、`vmtcache.txt` 未改；无残留游戏进程。
- 目标“23版x64源码层补齐”仍未完成，保持 active。

## 五、产物

- `work\src_backfill\v19_proplayer_dob.patch`
- `work\src_backfill\econ_item_schema.cpp.origV19`
- `work\x64test\v19_dob\server.dll`、`server.pdb`、`server_build.log`
- `work\x64test\v19_dob\client_console_v19_local_20261215.log`
- `work\x64test\v19_dob\dob_test.cpp`、`dob_test_output.txt`
- `work\x64test\v19_dob\v19_dob_evidence.txt`
