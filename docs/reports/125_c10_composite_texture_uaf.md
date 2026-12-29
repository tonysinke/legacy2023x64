# 125 · C10 0xC0000005 根因与修复：CCompositeTexture 生成线程 use-after-free

- 日期：2026-12-15
- 关联：报告 120（C10）、报告 124（0xC0000005 连接崩溃与同机端口冲突）
- 状态：**已定位并修复。`CCompositeTextureGenerator::GenerateThread` 未持有当前纹理的引用，主线程在 `Finalize()` 后可于同一帧 `ShouldRelease()` 释放对象，工作线程随后仍在虚调用 `GenerationComplete()`，造成 use-after-free 与 0xC0000005。已在工作线程出队时 `AddRef`、两段循环结束后 `Release`，重建并部署 `materialsystem.dll`。**

## 一、崩溃 dump 分析

分析了 4 个 2026-12-15 的 `csgo_win64` dump：

| dump | 时间 | 场景 | 进程 PID | 异常目标 |
|---|---|---|---|---|
| `csgo_win64.exe.9960.dmp` | 18:41:03 | C10 启动崩溃 | 0x26e8 (9960) | `0x28356B1937C` |
| `csgo_win64.exe.8296.dmp` | 18:41:50 | C10 启动崩溃 | 0x2068 (8296) | `0x20F90C4937C` |
| `csgo_win64.exe.18852.dmp` | 19:21:02 | 客户端连接崩溃 | 18852 | `0x252F041AD44` |
| `csgo_win64.exe.20560.dmp` | 19:21:33 | 客户端连接崩溃 | 20560 | `0x226FF7AAD44` |

- 四个 dump 的 WER/异常记录一致：BEX64、`StackHash_5b2f`、`PCH_79_FROM_ntdll+0x000000000009E0F4`、异常码 `0xC0000005`，异常参数 `[0]=8`（执行访问冲突）。
- 异常流上下文（`EXCEPTION_STREAM`）的 RIP 等于上述非法目标地址；线程列表中的异常线程上下文停在 `ntdll+0x9E0F4`（dump 时的异常处理/等待路径），不是实际发起虚调用的指令。
- 异常流栈指针指向的返回地址为 `materialsystem.dll+0x41559`，符号为
  `CCompositeTextureGenerator::GenerateThread + 0xE9`。旧二进制 PDB 行号为
  `src\materialsystem\composite_texture.cpp:1073`。
- 反汇编 `materialsystem.dll+0x41550` 附近：

```asm
0x41550  mov  rax, qword ptr [r14]   ; pTexture 的首指针 / vtable
0x41553  mov  rcx, r14               ; this = pTexture
0x41556  call qword ptr [rax+8]      ; pTexture->GenerationComplete()
0x41559  test al, al                 ; 返回地址（崩溃栈顶）
```

- 源码 1073 行：
  `while ( !m_bGenerateThreadExit && !pTexture->GenerationComplete() )`
- 异常上下文示例（dump 18852）：`r14=0x252C2CF5300`（pTexture）、
  `rax=0x252C2CF8C80`（从 `[r14]` 取得的首指针）；两者都位于堆区而非模块 vtable，
  说明对象已释放或首字段被破坏。dump 未包含这两个堆页，无法直接读取对象内容。
- `FunctorExecuteThread`（`jobthread.h:1292/1295`）位于更上层，确认这是材料系统的后台 job 线程。

## 二、根因

- `CCompositeTexture` 继承 `ICompositeTexture, CRefCounted<>`；`CRefCounted` 初始引用计数为 1。生成器在创建时把对象加入 `m_pPendingCompositeTextures` 和 `m_pGenerateQueue`，该初始引用代表生成器列表。
- `CCustomMaterial::AddTexture` 会 `AddRef()`；`CCompositeTexture::ShouldRelease()` 只在
  `GetRefCount() == 1 && IsReady()` 时返回 true，也就是只由生成器持有引用且生成就绪。
- `CCompositeTextureGenerator::GenerateThread` 从队列取出 `pTexture` 后没有额外持有引用：
  ```cpp
  pTexture = m_pGenerateQueue.Element( m_pGenerateQueue.Head() );
  m_pGenerateQueue.Remove( m_pGenerateQueue.Head() );
  // ... 直接使用 pTexture ...
  ```
- 主线程的 `Process()` 先遍历 `m_pPendingCompositeTextures`：若 `GenerationComplete()` 且
  `NeedsFinalize()`，调用 `Finalize()`，把对象移入 `m_pCompositeTextures`；随后在同一函数中遍历
  `m_pCompositeTextures`，满足 `ShouldRelease()` 时调用 `Release()`。
- 工作线程把生成阶段置为 `COMPLETE` 后，尚未重新求值第一个 `while` 条件时，主线程可能已完成
  `Finalize()` 并释放生成器引用；当没有其他引用（例如对应的自定义材质已经销毁）时，对象被 delete，
  工作线程随后在 `pTexture->GenerationComplete()` 的虚调用上访问已释放内存，跳到堆数据 pointer，
  触发执行访问冲突。第二个等待 `NeedsFinalize()` 的循环也存在同类窗口。
- 四个 dump（包括原始 C10 启动崩溃与对端口冲突复现的连接崩溃）共享同一 `GenerateThread`
  调用点，证明 C10 与该连接崩溃是同一个根因。

## 三、修复

- 修改 `src\materialsystem\composite_texture.cpp` 的
  `CCompositeTextureGenerator::GenerateThread()`：
  - 在队列锁内取出 `pTexture` 后调用 `pTexture->AddRef()`；
  - 两段生成/等待循环结束后调用 `pTexture->Release()`。
- 该引用覆盖工作线程对 `pTexture` 的全部使用期；主线程的 `ShouldRelease()` 在引用计数大于 1 时不会
  释放对象，工作线程退出使用后再归还引用。
- 补丁：`work\src_backfill\composite_texture_worker_ref.patch`。
- `materialsystem_win64.vcxproj` v143 Release x64 构建成功（`MATSYS_EXIT=0`）：
  - 新 `materialsystem.dll` **1,171,456 字节**，SHA-256
    `567075183965893d33563bc1465ffc5d5aa772680b14ec3d676c8998ae0a0a0d`。
  - 旧 DLL（SHA `791bdf0a...`）已备份为
    `bin\x64\materialsystem.dll.bak_preC10workerref_20261215`。

## 四、验证

### 4.1 端口冲突崩溃对比（修复前/后）

- 修复前（旧 DLL）：专用服务器监听 `27015`、客户端使用默认端口
  `+connect 127.0.0.1:27015` 两次分别在约 14–15 秒以 `0xC0000005` 退出（19:21:02、19:21:33，
  对应 18852/20560 dump）。
- 修复后（新 DLL），同一配置：
  - 第 1 次客户端存活 25 秒（手动停止）；
  - 第 2 次客户端完成 30 次连接重试（约 60 秒）后显示 `Connection failed`，全程未崩溃；
  - 期间没有新的 `csgo_win64` WER 崩溃事件。
- 该配置因同机端口重叠不会连接成功（服务器与客户端端口冲突），但用同一触发路径确认了崩溃已消失。

### 4.2 本地启动与 C10 回归

- 连续 3 次普通 `+map de_dust2` 启动，每次观察 40 秒，三次均存活，无崩溃事件。
- 这覆盖了报告 120 中 C10 的本地启动场景；原始 18:41 的两个 dump 也属于该场景。

### 4.3 正常 C7 通道回归

- 修复后使用干净端口配置（服务器 `27016`，客户端 `+clientport 27020`）：
  - 客户端连接成功，服务器 `status` 显示 1 human、玩家 active；
  - 客户端 RCON `echo` 成功；
  - 服务器 RCON `changelevel de_inferno` 成功，玩家保持 active；
  - 客户端 RCON `quit` 后客户端进程退出；
  - 无崩溃事件。
- 关闭端口冲突场景的客户端后无残留 `csgo_win64`/`srcds_x64`/`excwatch` 进程；官方 VPK、DLL、`vmtcache.txt` 未改。

## 五、剩余边界

- C10 的根因已修复；建议后续继续常规回归，确认长时间运行不再出现同签名 0xC0000005。
- C7 的“连续换图时向服务器发送命令过多”和“真实 UI 换图后退出”场景仍未复现；报告 124 的 RCON 换图/退出测试保持通过。
- CCompositeTexture 的修复只增加工作线程处理期间的引用，不改变生成内容；若仍有异常，继续用
  `scripts\parse_minidump.py` 与 DbgHelp 符号解析定位。
- 目标“23版x64全面补齐”尚未完成，保持 active。

## 六、产物与证据

- `work\src_backfill\composite_texture_worker_ref.patch`
- `work\x64test\c10_workerref\materialsystem_build.log`
- `work\x64test\c10_workerref\dump_manifest.csv`
- `work\x64test\c10_workerref\dump_analysis_csgo_win64.exe.{9960,8296,18852,20560}.dmp.txt`
- `work\x64test\c10_workerref\pdb_symbols_materialsystem.txt`
- `work\x64test\c10_workerref\client_console_trial2_60s_20261215.log`
- `work\x64test\c10_workerref\client_console_local_trial{1,2,3}_20261215.log`
- `work\x64test\c10_workerref\client_console_clean_regression_20261215.log`
- 原始 dump：`D:\Program Files\vibran\Crash\csgo_win64.exe.{9960,8296,18852,20560}.dmp`
- 分析工具：`scripts\parse_minidump.py`、`work\pdbtool\resolve_pdb.cpp`
