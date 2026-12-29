# 179 · 报告 90 剩余待定项：`SetReserveAmmoCount` 参数栈顺序与 `+0x96C` 同名偏移碰撞

- 日期：2026-12-16
- 关联：`links\2023_reverse\90_GiveAmmo双路径与备弹落点闭合报告.md` 第六节待定项
- 状态：**已逐字节确认出生路径调用的是 `CBaseCombatWeapon::SetReserveAmmoCount(ammoPos, nCount, bSuppressSound, pForcedOwner)`（不是 `GiveAmmo`）；`101D92D9`/`101DFFFB` 属于 `CBaseCombatCharacter` 的同偏移字段，不是武器 reserve 字段。**

## 一、0x101EBF70 的身份更正

2023 `server.dll` 的 `0x101EBF70` 在 `server23_name_overlay_v2.csv` 中对应：

```text
0x101ebf70, 564, 0x107dbc70, 464,
?SetReserveAmmoCount@CBaseCombatWeapon@@QAEHW4AmmoPosition_t@@H_NPAVCBaseCombatCharacter@@@Z
```

对应 2019 源码 `src\game\shared\basecombatweapon_shared.cpp`：

```cpp
int CBaseCombatWeapon::SetReserveAmmoCount(
    AmmoPosition_t nAmmoPosition, int nCount, bool bSuppressSound = false,
    CBaseCombatCharacter *pForcedOwner = NULL );
```

报告 90 将其称为 `GiveAmmo` 是名称误记；实际函数是 `SetReserveAmmoCount`。
2023 反编译签名中的四个参数与源码完全一致；函数内：

- `param_2` = `nAmmoPosition`（1/2）
- `param_3` = `nCount`
- `param_4` = `bSuppressSound`（为 0 才播放 `BaseCombatCharacter.AmmoPickup`）
- `param_5` = `pForcedOwner`（可为空，空时取武器 owner）

## 二、出生路径四参数栈顺序（逐字节）

`0x10214F71` 段：

```asm
10214f71  push 0
10214f73  push 1
10214f75  push 1
10214f77  call [eax+0x594]   ; GetMaxClip(1)，ret 4，只消耗最后一个 push 1
10214f7d  push eax           ; nCount = maxClip
10214f7e  push 1             ; nAmmoPosition = PRIMARY
10214f80  mov ecx, edi       ; this = weapon
10214f82  call 0x101ebf70
```

`GetMaxClip` 的 `ret 4` 只弹掉最后一个参数，因此最前面的 `push 0`、`push 1` 留在栈上，
成为 `SetReserveAmmoCount` 的 `pForcedOwner=0`、`bSuppressSound=1`。最终 callee 视角为：

```text
SetReserveAmmoCount( nAmmoPosition=1, nCount=maxClip,
                     bSuppressSound=1, pForcedOwner=NULL )
```

secondary 调用次序完全相同（`push 0, push 1, push 2`，`GetMaxClip(2)`，再 `push eax, push 2`）：

```text
SetReserveAmmoCount( nAmmoPosition=2, nCount=maxClip,
                     bSuppressSound=1, pForcedOwner=NULL )
```

## 三、对报告 90 “写入值公式”的更正

`SetReserveAmmoCount` 源码 player 分支：

```cpp
int iMax = GetAmmoDef()->MaxCarry( nAmmoType, pPlayer );
iAdd = MIN( nCount, iMax - pPlayer->GetAmmoCount( nAmmoType ) );
int iTotal = MIN( nCount, iMax );
pPlayer->SetAmmoCount( iTotal, nAmmoType );
return iAdd;
```

2023 反编译同样表现为：

- **写入 `m_iAmmo` 的值**是 `MIN(nCount, iMax)`；
- 函数**返回值**是 `MIN(nCount, iMax - current)`。

报告 90 第五节的“写入值 = min(请求量, maxReserve − 当前值)”把**返回值**误写成了**写入值**。
在出生路径 `current == 0` 时两者相等，因此“cvar 抬高被 clip 上限卡住”的实测解释仍成立；
但非零 current 时，实际写入可能比 `maxReserve - current` 更大。cold path 也是写入
`MIN(nCount, GetReserveAmmoMax( nAmmoPosition ))`，返回 `MIN(nCount, max - current)`。

## 四、`101D92D9` / `101DFFFB` 的偏移碰撞确认

### 4.1 `101D92D9`

- 所属函数 `0x101D91C0` 设置 vtable `0x1084AB64`，对应 `CBaseCombatCharacter`
  （`23_虚表清单_server.csv` 中 `CBaseCombatCharacter,0x1084AB64,357,...`）。
- 反汇编：

```asm
101d92d9  lea esi, [ebx+0x96c]
101d92df  nop
101d92e0  lea ecx, [esi-4]
101d92e3  mov dword ptr [esi], 0xbf800000
101d92e9  mov dword ptr [ecx], 0x1084ab54   ; IntervalTimer vtable
101d92ef  push esi
101d92f0  call 0x10059d70
```

这里 `+0x96C` 是 `CBaseCombatCharacter` 内嵌的 **4 个 `IntervalTimer` 对象数组**（每个 0xc 字节）的起始地址，
不是 `CBaseCombatWeapon` 的 `m_iPrimaryReserveAmmoCount`。

### 4.2 `101DFFFB`

- 所属函数 `0x101DFF50` 在 `23_全模块函数聚类明细_v47.csv` 中被归入
  `AI/NPC框架 / RTTI CBaseCombatCharacter`。
- 反汇编：

```asm
101dfff8  lea eax, [eax+eax*2]
101dfffb  movss xmm1, dword ptr [esi+eax*4+0x96c]
101e0004  comiss xmm1, dword ptr [0x1081f6dc]
```

这里同样是 `CBaseCombatCharacter` 内 `+0x96C` 的 IntervalTimer/相关数组元素（float），
不是武器 reserve 字段。报告 90 已将 `101DFFFB` 标为“越界/非本字段语义，存疑”，
本轮通过所属函数 RTTI/虚表归属确认是**同偏移的不同类字段**。

## 五、结论

- 报告 90 待定项“GiveAmmo 四参数栈顺序”闭合，并更名/更正为
  `CBaseCombatWeapon::SetReserveAmmoCount(ammoPos, nCount, bSuppressSound, pForcedOwner)`。
- 报告 90 待定项“101D92D9/101DFFFB 对 +0x96C 的语义归属”闭合：
  两者均属于 `CBaseCombatCharacter` 的 IntervalTimer 数组/相关字段，与武器 reserve 字段是偏移碰撞。
- 报告 90 的 cvar-cap-by-clip 结论在出生路径仍成立；但“写入值 = min(request, max-current)”
  应更正为“返回值 = min(request, max-current)，写入值 = min(request, max)”。
- 本轮为二进制取证/身份与语义确认，无源码修改、无新构建产物；目标保持 active。
