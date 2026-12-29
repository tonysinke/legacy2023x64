# 110 · `shaderapidx9.dll` 源码重建与 NVAPI 失败降级（移除 NVAPI 二进制补丁）

- 日期：2026-12-15
- 关联：报告 96（NVAPI 二进制致命分支补丁）、报告 109（其余模块二进制补丁清理）
- 状态：**`shaderapidx9.dll` 已用 VS2022/v143 从源码重建并部署。NVIDIA 上 NVAPI 初始化失败由 `Error()+return false` 改为一次性告警后继续走非 NVAPI 路径，测试运行的 NVAPI 二进制补丁已移除；主菜单与 `de_dust2` 验证通过。真实 NVAPI 功能（驱动配置修复/异步 StretchRect 加速）仍不可用。**

## 一、背景与源码修改

- 此前测试运行的 `shaderapidx9.dll` 在 RVA `0x21A06`（文件偏移 `0x20E06`）把 `75 1B` 改为 `EB 1B`，跳过 NVIDIA 上 NVAPI 初始化失败后的致命分支。
- 检查链接来源：
  - `src\thirdparty\nvidia\nvapi\lib\x64\nvapi.lib` 只有 7,208 字节，与 `_stublib\nvapi.lib` 相同；其字符串含 `NvAPI_Initialize` 而无 `NvAPI_QueryInterface`，是 x64 端口自行准备的 NVAPI 桩库，不是完整 NVAPI SDK。
  - `src\thirdparty\nvidia\nvapi\nvapi_stub.cpp` 注释明确说明：仓库内原 `nvapi.lib` 是 Git LFS 指针，本机无 NVIDIA NVAPI SDK；桩只用于让 2019 源码在 x64 下编译，NVAPI 在 CS:GO 中只用于两个可选优化，原两处调用已有失败兜底，唯独初始化结果仍被当作致命错误。
  - 系统 `C:\Windows\System32\nvapi64.dll` 仅导出 `nvapi_Direct_GetMethod` 与 `nvapi_QueryInterface` 两个接口，没有可直接链接的完整 SDK 导入库。
- 源码修改（`src\materialsystem\shaderapidx9\shaderapidx8.cpp`）：
  - 原代码在 `g_pHardwareConfig->Caps().m_VendorID == VENDORID_NVIDIA && m_NVAPI_initStatus != NVAPI_OK` 时调用 `Error(...)` 并 `return false`。
  - 改为：记录一次性 `Warning("Failed to initialize NVAPI with error (0x%08X); continuing without NVAPI support.\n", ...)` 后继续执行，不再返回失败。
  - 这是 x64 端口针对 NVAPI 桩的兼容降级，行为与既有二进制补丁等价；没有修改 NVAPI 桩或其他渲染路径。
- 源文件/补丁：
  - 工作副本：`src\materialsystem\shaderapidx9\shaderapidx8.cpp`
  - 暂存：`work\src_backfill\shaderapidx8.cpp`、`.orig`、`shaderapidx8_nvapi_fallback.patch`

## 二、构建结果

- 工程：`src\materialsystem\shaderapidx9\shaderapidx9_win64.vcxproj`，Release|x64，`PlatformToolset=v143`，SDK `10.0.19041.0`。
- `MSBUILD_EXIT=0`；确认 `shaderapidx8.cpp` 被重新编译并成功链接。
- 输出：`shaderapidx9.dll` **862,208 字节**，SHA-256
  `50294b8e7293a201127fbe4fed8c1dd8a4f6c93e17c55552a7ff9cf596d6457b`；`shaderapidx9.pdb` 10,170,368 字节。
- 构建日志：`shaderapidx9_v143_build_nvapifallback.log`（394,987 字节，0 error；仅包含既有 C4819 等 warning）。
- 与旧产物对比：
  - 原测试运行二进制补丁版：854,016 字节，SHA-256 `69ff3f4b...`（备份 `.bak_preSourceNvapiFallback_20261215`）。
  - 修复前工作副本源码构建（等同旧 `pre-NvapiBypass` 备份）：854,016 字节，SHA-256 `6d3b15dd...`。

## 三、实机验证

测试运行当前使用源码构建的 `shaderapidx9.dll`（SHA `50294b8e...`）；本轮开始前备份了二进制补丁版。

### 3.1 主菜单（30 秒）

- 参数：`-console -condebug -insecure -novid -worldwide -d3d9ex -windowed -noborder -w 1280 -h 720`。
- 进程存活（pid 8688），窗口标题正常；运行模块列表包含 `shaderapidx9.dll`、`panorama.dll`、`engine.dll`、`vaudio_miles.dll` 等。
- 日志：12,099 字节/160 行；`Engine Error` 0；`Failed to load sound` 0；`Unable to load voice codec` 0；`Failed to init phonon` 1；`Unable to localize` 14。
- NVAPI 降级 `Warning` 文本未出现在 console.log（与源码补丁的 `Msg` 类似，未被当前日志捕获）；但主菜单在 NVIDIA 硬件上正常启动，不再因 NVAPI 桩失败而中止。

### 3.2 `de_dust2`（40 秒）

- 40 秒本地局进程存活（pid 7964），CPU 约 75.2 秒，工作集约 2.45 GB；模块列表包含 `shaderapidx9.dll`。
- 日志：40,593 字节/774 行；`Host_NewGame` 2、`de_dust2` 8、`Engine Error` 0、`Failed to load sound` 0、`Unable to load voice codec` 0、`Failed to init phonon` 1、`Unable to localize` 36。
- 运行结束后无 csgo_win64/srcds_x64 残留进程。

测试运行当前主要模块：engine `06071e60...`、client_panorama `e26fa692...`、panorama `8eae0d18...`、shaderapidx9 `50294b8e...`、vaudio_miles `5436473e...`、vaudio_celt `2863a03e...`、server 原版 `9f6403f0...`。

## 四、边界与下一步

- 本轮只移除了 NVAPI 初始化失败的致命错误；x64 端仍使用 NVAPI 桩，真实 NVAPI 初始化、`ScanAndFixNvDriverProfiles` 驱动配置修复和 `NvAPI_D3D9_StretchRectEx` 异步加速均未恢复。源码原本用于防止旧 NVIDIA 驱动下“穿透烟雾”问题的保护检查，在 NVAPI 不可用时也不再阻止运行。
- 若以后获得兼容的 x64 NVAPI SDK/导入库，应在保持现有降级的同时恢复真实 NVAPI 路径；否则该降级会保留。
- 本地化警告（主菜单 14、进图 36）和材质警告仍在；`vaudio_speex` x64、真实 x64 Steam Audio/phonon 空间音频、实际麦克风/联机语音传输、V1/V2/V4/V5、V6 数值回退、V7/V8/V10 及其余模块/源码回填仍未完成。
- 目标“23版x64全面补齐”尚未达到，继续保持 active。

## 五、产物

- `work\src_backfill\deploy_round10_shaderapidx9.csv`
- `work\src_backfill\shaderapidx8.cpp`、`shaderapidx8.cpp.orig`、`shaderapidx8_nvapi_fallback.patch`
- `work\x64test\shaderapibuild\shaderapidx9.dll`、`shaderapidx9.pdb`
- `work\x64test\shaderapibuild\shaderapidx9_v143_build_nvapifallback.log`
- `work\x64test\shaderapibuild\console_shaderapi_nvapifallback_mainmenu_20261215.log`、`console_shaderapi_nvapifallback_dedust2_20261215.log`
- `work\x64test\shaderapibuild\shaderapibuild_evidence.csv`
- 测试运行备份：`bin\x64\shaderapidx9.dll.bak_preSourceNvapiFallback_20261215`、`shaderapidx9.dll.bak_preNvapiBypass_20261215`
