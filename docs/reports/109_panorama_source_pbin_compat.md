# 109 · `panorama.dll` 源码重建、`code.pbin` 兼容分支与二进制补丁移除

- 日期：2026-12-15
- 关联：报告 96（code.pbin 二进制签名补丁）、报告 104（panorama.dll 尚未源码重建）
- 状态：**`panorama.dll` 已用 VS2022/v143 从源码重建并部署，测试运行的 pbin 二进制补丁已移除。源码在正常签名校验失败后，仅对已知修改版 Legacy `code.pbin`（大小 + CRC32 指纹）放行；主菜单和 `de_dust2` 验证通过。去掉兼容分支的对照构建以 `0xC0000005` 崩溃，证明该兼容分支仍必需。**

## 一、背景与源码修改

- 报告 96 中测试运行的 `panorama.dll` 使用二进制补丁跳过 `code.pbin` 完整性校验失败；报告 104 虽已把 UIEventSet 修复写入源码，但只重建了 `client_panorama.dll`/`panorama_client`，`panorama.dll` 未重建。
- `source2/panoramauiengine.cpp` 的 `PanoramaResourceFileIntegrityCheck()` 先检查 PAN 头、版本、build 号，再用 `CertificateDataV2` 做 RSA 签名验证；`CODE.PBIN` 当前为：
  - 4,704,516 字节
  - SHA-256 `88621f424a16e55aa07520a5ae6ee582eb2d8942d2ad5ab8012e5303b3e7fdae`
  - CRC32 `0xAC1AC976`
  - 尾部 build `13881`
- 源码改动：
  - 在 `PanoramaResourceFileIntegrityCheck()` 前加入局部 CRC32 计算函数。
  - 当 `launcher_keypair_verifymsg()` 返回失败时，仅在 `bSignedBuild && numFileBytes == 4704516` 且整文件 CRC32 为 `0xAC1AC976` 时允许继续加载；正常签名校验路径完全保留，其他签名失败资源仍被拒绝。
  - 该兼容路径仅针对当前已知的修改版 `code.pbin`，没有改变引擎 build 号或网络协议版本。
- 源文件/补丁：
  - 工作副本：`src\panorama\source2\panoramauiengine.cpp`
  - 暂存：`work\src_backfill\panoramauiengine.cpp`、`.orig`、`panoramauiengine_pbincompat.patch`
  - 对照构建的干净源文件：`work\x64test\panoramabuild\panoramauiengine.nocompat.cpp`

## 二、构建结果

- 工程：`src\panorama\panorama_win64.vcxproj`，Release|x64，`PlatformToolset=v143`，SDK `10.0.19041.0`。
- **带兼容分支**：`MSBUILD_EXIT=0`；`uievent.cpp` 与 `panoramauiengine.cpp` 均已重新编译，输出：
  - `panorama.dll` **3,097,600 字节**，SHA-256
    `8eae0d18d52af501b23fa96e3dd8c0525ae06dc7d82a63dc619cdf6812214b88`
  - `panorama.pdb` 31,019,008 字节
  - 构建日志 201,415 字节
- **无兼容分支对照**：仅回退 pbin 兼容代码、其余源码相同，`MSBUILD_EXIT=0`，输出 3,097,600 字节，SHA-256 `00ae81e5f8f80ef91b1de3a2987f67c56c5e98621f27e8ee9ec4edc29f3cc0a9`；保留作对照。
- 兼容版构建同时合并了 `src\panorama\uievent.cpp` 的 UIEventSet 修复，因此 `panorama.dll` 不再需要旧的 UIEventSet 处理（本轮未依赖过该补丁）。

## 三、实机验证

测试运行当前已部署兼容版 `panorama.dll`（SHA `8eae0d18...`）；旧二进制补丁版保存为
`bin\x64\panorama.dll.bak_preSourcePbinCompat_20261215`（SHA `ea232f8f...`）。

### 3.1 主菜单（带兼容分支）

- 启动 30 秒进程存活；运行中模块列表确认加载 `panorama.dll`、`panoramauiclient.dll`、`panorama_text_pango.dll`、`client_panorama.dll`、`engine.dll`，`-condebug` 日志中无 `Engine Error`。
- 主菜单日志：12,099 字节、160 行；`Unable to localize` 14；`Failed to init phonon` 1；无 `Failed to load sound`、无 `Unable to load voice codec`、无 matchmaking 告警。
- 恢复兼容版后复测 20 秒：进程存活，日志 12,030 字节/159 行，`Engine Error` 0、phonon 1、localize 14。
- 兼容分支的 `Msg` 文本没有出现在 `console.log` 中（该检查发生在日志捕获前或该路径的日志被抑制）；但下方无兼容对照崩溃证明兼容分支实际生效。

### 3.2 `de_dust2`（带兼容分支）

- 40 秒本地局进程存活，CPU 约 104 秒、工作集约 2.52 GB；模块列表含源码构建的 `panorama.dll`。
- 日志：48,793 字节、902 行；`Host_NewGame` 2、`de_dust2` 8、`Engine Error` 0、`Failed to load sound` 0、`Unable to load voice codec` 0、`Failed to init phonon` 1、`Unable to localize` 38。
- 相比部署前，新的源码 `panorama.dll` 可正常加载修改版 pbin 并进入地图。

### 3.3 无兼容分支对照

- 部署 SHA `00ae81e5...` 的对照 `panorama.dll` 后启动主菜单：进程 17 秒后退出，退出码 `-1073741819`（`0xC0000005`），未生成新的 `console.log`。
- 该对照仅移除了 pbin 兼容代码，其他源码/对象一致，说明当前修改版 `code.pbin` 仍然需要该兼容分支。
- 对照结束后已恢复兼容版 `panorama.dll`，测试运行当前运行正常；无残留 csgo_win64/srcds_x64 进程。

测试运行当前主要模块：engine `06071e60...`、client_panorama `e26fa692...`、panorama `8eae0d18...`、vaudio_miles `5436473e...`、vaudio_celt `2863a03e...`、server 原版 `9f6403f0...`。

## 四、边界与下一步

- 该兼容分支是按当前 `code.pbin` 的完整文件 CRC32/大小固定指纹放行；如果用户再次修改 `code.pbin`，需要更新指纹或重新考虑兼容策略。没有官方私钥，无法恢复该修改版资源的真实 RSA 签名。
- 之前的 `panorama.dll` 二进制补丁已从测试运行移除并保留备份；`shaderapidx9.dll` 的 NVAPI 二进制补丁仍在，是下一个需要源码化的模块。
- 本地化缺失仍在：主菜单 14、进图 38 条 `Unable to localize`。已确认测试运行 `resource/csgo_schinese.txt`（UTF-8）与 `csgo_english.txt`（UTF-16）缺少这些 token，德语/繁体中文等语言含部分 Legacy token，CS:GO VPK 不包含松散 `resource/csgo_*.txt`；更像 2019 UI 与 2023 语言包不一致，尚需单独处理。
- `vaudio_speex` x64、真实 x64 Steam Audio/phonon 空间音频、实际麦克风/联机语音传输、其他 x64 模块及源码回填仍未完成。
- 目标“23版x64全面补齐”尚未达到，继续保持 active。

## 五、产物

- `work\src_backfill\deploy_round9_panorama.csv`
- `work\src_backfill\panoramauiengine.cpp`、`panoramauiengine.cpp.orig`、`panoramauiengine_pbincompat.patch`
- `work\x64test\panoramabuild\panorama_pbincompat.dll`、`panorama_pbincompat.pdb`
- `work\x64test\panoramabuild\panorama_nocompat.dll`、`panoramauiengine.nocompat.cpp`
- `work\x64test\panoramabuild\panorama_v143_build_pbincompat.log`、`panorama_v143_build_nocompat.log`
- `work\x64test\panoramabuild\console_panorama_pbincompat_mainmenu_20261215.log`、`console_panorama_pbincompat_dedust2_20261215.log`、`console_panorama_restored_compat_mainmenu_20261215.log`
- `work\x64test\panoramabuild\launch_progress_nocompat_20261215.log`
- `work\x64test\panoramabuild\panoramabuild_evidence.csv`
