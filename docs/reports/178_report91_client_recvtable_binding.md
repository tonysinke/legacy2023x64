# 178 · 报告 91 待定项：client 侧 reserve 字段 RecvTable 绑定确认

- 日期：2026-12-16
- 关联：`links\2023_reverse\91_client侧备弹显示读取源实证报告.md` 第六节待定项 3
- 状态：**已确认 2023 `client.dll` 中 `m_iPrimaryReserveAmmoCount`/`m_iSecondaryReserveAmmoCount` 通过标准 RecvProp 绑定到 `+0x327C`/`+0x3280`，proxy 为 `RecvProxy_Int32ToInt32`；未修改源码。**

## 一、2023 client.dll 证据

字符串（正确 VA，来自 `client.dll` 的 RVA）：
- `m_iPrimaryReserveAmmoCount` = `0x10B8FE24`
- `m_iSecondaryReserveAmmoCount` = `0x10B8FE04`

在 `client.dll` 的 `.text` 中，`0x10007020` 起的 RecvProp 初始化代码：

```asm
10007027  mov dword ptr [0x1534e5ac], 0x10b8fe24   ; name = m_iPrimaryReserveAmmoCount
10007031  mov dword ptr [0x1534e5d8], 0x327c       ; ★ offset = 0x327C
1000704f  mov dword ptr [0x1534e5cc], 0x102a69a0   ; ★ proxy
...
100070a6  mov dword ptr [0x1534e5e8], 0x10b8fe04   ; name = m_iSecondaryReserveAmmoCount
100070b0  mov dword ptr [0x1534e614], 0x3280       ; ★ offset = 0x3280
100070ce  mov dword ptr [0x1534e608], 0x102a69a0   ; ★ proxy
```

`0x102A69A0` 的函数体：

```asm
102a69a0  push ebp
102a69a1  mov  ebp, esp
102a69a3  mov  eax, dword ptr [ebp+8]    ; pData
102a69a6  mov  ecx, dword ptr [eax+8]    ; pData->m_Value.m_Int
102a69a9  mov  eax, dword ptr [ebp+0x10] ; pOut
102a69ac  mov  dword ptr [eax], ecx      ; *pOut = value
102a69ae  pop  ebp
102a69af  ret
```

与源码 `src\public\dt_recv.cpp` 的默认：

```cpp
void RecvProxy_Int32ToInt32( const CRecvProxyData *pData, void *pStruct, void *pOut )
{
    *((uint32*)pOut) = (uint32)pData->m_Value.m_Int;
}
```

一致。因此 client 侧这两个字段确实由标准 `RecvProxy_Int32ToInt32` 经网络同步到 `+0x327C`/`+0x3280`，没有额外的本地计算 proxy。

## 二、结论与边界

- 报告 91 中“client 侧 0x327C/0x3280 是网络同步的 reserve 字段，写侧仅构造函数/Reset 清零”
  得到 RecvTable 直接证据支持。
- 报告 91 待定项 3（“网络层 RecvTable 绑定未逐条 dump”）对这两个 reserve 字段已闭合。
- 报告 91 待定项 1（`0x1024FF90`）已在报告 177 确认为 `SendProxy_Int32ToInt32`。
- 报告 91 剩余待定项：90 号 GiveAmmo 参数栈顺序与 `101D92D9/101DFFFB` 语义。
- 本轮为二进制取证，无源码修改、无新构建产物；目标保持 active。
