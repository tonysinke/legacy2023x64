# 177 · 报告 91 待定项：`0x1024FF90` 身份确认为 `SendProxy_Int32ToInt32`

- 日期：2026-12-16
- 关联：`links\2023_reverse\91_client侧备弹显示读取源实证报告.md` 第六节待定项 1
- 状态：**已确认 2023 `server.dll` 的 `0x1024FF90` 是通用默认发送代理 `SendProxy_Int32ToInt32`，不是备弹专用的 proxy/getter。**

## 一、2023 侧证据

- `server23_ghidra_funcs.csv` 中 `FUN_1024ff90` 长度为 15 字节；反汇编：

```asm
1024ff90  push ebp
1024ff91  mov  ebp, esp
1024ff93  mov  eax, dword ptr [ebp+0x10]   ; pData
1024ff96  mov  ecx, dword ptr [eax]
1024ff98  mov  eax, dword ptr [ebp+0x14]   ; pOut
1024ff9b  mov  dword ptr [eax], ecx
1024ff9d  pop  ebp
1024ff9e  ret
```

即把 `pData` 指向的 32 位整数原样写入 `pOut`，没有任何备弹换算、钳制或字段偏移判断。

## 二、与 2019 参考符号对照

- `server_19_x86_symbols.csv`：
  `0x108120b0 ?SendProxy_Int32ToInt32@@YAXPBVSendProp@@PBX1PAVDVariant@@HH@Z`
  （`dt_send.cpp.obj`，函数名完全限定）。
- 2019 参考构建 `work\server_19_x86_dbg.dll` 在 `0x108120b0` 的机器码：

```asm
108120b0  mov eax, dword ptr [esp+0xc]    ; pData
108120b4  mov ecx, dword ptr [eax]
108120b6  mov eax, dword ptr [esp+0x10]   ; pOut
108120ba  mov dword ptr [eax], ecx
108120bc  ret
```

与 2023 `0x1024FF90` 指令语义完全一致，仅 2023 版保留了帧指针（`push ebp/mov ebp,esp`）。

- 源码中的对应定义（`src\public\dt_send.cpp`）：

```cpp
void SendProxy_Int32ToInt32( const SendProp *pProp, const void *pStruct,
                             const void *pData, DVariant *pOut, int iElement, int objectID )
{
    pOut->m_Int = *((int*)pData);
}
```

- 2023 侧 0x101EBD51 把 `0x1024FF90` 写入 SendProp 构造结构；该字段即默认 SendProxy。
  因此报告 91 中“server 侧两个 reserve 字段共用的 proxy/getter”应理解为**默认 int 发送代理**，
  不是与备弹字段绑定的特殊函数。

## 三、结论

- `0x1024FF90` 的身份是 **`SendProxy_Int32ToInt32`**。
- 该结论不影响报告 91 的备弹显示结论，只关闭其中“proxy/getter 身份未定位”的待定项。
- 报告 91 中仍待处理：client 侧 reserve 字段的 RecvTable 绑定、90 号 GiveAmmo 参数栈顺序与
  `101D92D9/101DFFFB` 语义。

## 四、产物与验证

- 本轮为二进制取证/身份确认，无源码修改、无新构建产物。
- 复核输入：
  - `links\legacy_install\csgo\bin\server.dll`（2023 x86 server）
  - `work\server23_ghidra_funcs.csv`
  - `work\server_19_x86_symbols.csv`
  - `work\server_19_x86_dbg.dll`（2019 x86 调试参考）
  - `work\fullbuild\csgo_legacy\src\public\dt_send.cpp`
- 目标仍保持 active，资源层未修改。
