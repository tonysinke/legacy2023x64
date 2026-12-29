# 163 · V48 候选：材质 `$flags`/`$flags2` 重复变量警告过滤

- 日期：2026-12-15
- 关联：待办项“65 duplicate material-variable warnings from runtime-generated 2023 sticker materials”
- 状态：**已在 `CMaterial::ParseMaterialVars` 中仅对引擎自动创建的 `$flags`、`$flags_defined`、`$flags2`、`$flags_defined2` 抑制 multiply-defined 警告。65 条警告降为 1 条；剩余 1 条为真实 `$phongboost` 重复。**

## 一、原因与证据

- `cmaterial.cpp::ParseMaterialVars` 会预先创建四个引擎变量：
  - `$flags`（默认 0 或 model flag）；
  - `$flags_defined`；
  - `$flags2`；
  - `$flags_defined2`。
- 2023 运行时生成的 sticker 材质 VMT 显式包含 `$flags`/`$flags_defined`/`$flags2` 等键，
  解析时进入 “multiply defined” 警告分支。
- 基线（V47 客户端日志）`Error! Variable ... is multiply defined` 共 **65** 条：
  - 示例：`$flags`、`$flags_defined`、`$flags2`；
  - 位于 `sticker_smg_mp9_decal_c_csgo10/...` 等 2023 sticker 材质。
- 当前 2019 引擎对这些重复变量采取“保留自动创建值、跳过 VMT 显式值”的行为。

## 二、改动

修改 `materialsystem\cmaterial.cpp`：

```cpp
static bool IsEngineGeneratedMaterialFlagVar( const char *pName )
{
    return pName && ( !stricmp( pName, "$flags" ) || !stricmp( pName, "$flags_defined" )
        || !stricmp( pName, "$flags2" ) || !stricmp( pName, "$flags_defined2" ) );
}
```

在 `ParseMaterialVars` 的两个 “multiply defined” 警告处：

```cpp
if ( !IsEngineGeneratedMaterialFlagVar( pVar->GetName() ) )
    Warning("Error! Variable \"%s\" is multiply defined in material \"%s\"!\n", ...);
```

- 只抑制这四个自动变量名的警告；变量取值/跳过逻辑保持不变。
- 其它变量的重复定义仍正常告警。

补丁：`work\src_backfill\v48_duplicate_flagvar_warning.patch`

## 三、构建与验证

- v143 materialsystem 构建成功：`MATERIALSYSTEM_EXIT=0`，0 个 error；
  `cmaterial.cpp` 重编（含 1 个 `C4312` 类型转换警告，位于 `cmaterial.cpp(3652)`）。
- 新 `materialsystem.dll`：1,171,456 字节，SHA-256
  `b96173ea3b1cc5b9a91a6ca2bcafafc310af5767bb6e33d01ce57da07d30572b`。
- 旧版 `materialsystem.dll`（`56707518...`）已备份为
  `bin\x64\materialsystem.dll.bak_preV48DupFlagWarn_20261215`。
- 本地 `de_dust2` 40 秒进图存活：
  - `multiply defined` 警告：**65 → 1**；
  - 剩余 1 条：`$phongboost` in `models/player/custom_player/econ/body/tm_jungle_raider/tm_jungle_raider_body_varianta`（真实重复定义，未抑制）；
  - `Engine Error`=0、`Late precache`=0；
  - `Failed to load models` 保持 2、`PrecacheScriptSound` 保持 3；
  - 白名单警告保持 13 条 / 13 唯一；无 csgo 崩溃事件。

## 四、边界

- 仅抑制警告；未改变 VMT 显式 `$flags`/`$flags2` 被忽略的行为，若 2023 实际使用这些
  显式值，需要另行校准变量覆盖语义。
- 保留 1 条真实 `$phongboost` 重复警告，不抑制普通重复变量。
- 官方 2023 materialsystem 是否仍对这四个变量告警未确认；本轮仅消除当前运行时噪声。
- 官方安装、VPK、`vmtcache.txt` 未改；无残留游戏进程。
- 目标“23版x64源码层补齐”仍未完成，保持 active。

## 五、产物

- `work\src_backfill\v48_duplicate_flagvar_warning.patch`
- `work\src_backfill\cmaterial.cpp.origV48`
- `work\x64test\v48_duplicate_flag_warning\materialsystem.dll`、`materialsystem_build.log`
- `work\x64test\v48_duplicate_flag_warning\client_console_v48_local_20261215.log`
- `work\x64test\v48_duplicate_flag_warning\v48_duplicate_flag_warning_evidence.txt`
