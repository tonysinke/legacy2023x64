# 92 · 2019 x86 server 符号参考构建（DLL + PDB + MAP + 符号表）

- 日期：2026-12-15
- 目的：给 19↔23 函数级差分提供带符号、带源文件归属的 2019 x86 server 参考。
- 性质：只读外部输入，产物全部写入本工作区。

## 一、输入与重链接

沿用 r54h 严格链接的输入清单：

`<local-workspace>\temp\r53\link_strict_r54h.rsp`

改动（写入 `work\link_19_dbg.rsp`）：

1. `/OUT`、`/IMPLIB`、`/PDB` 改到本工作区 `work\`；
2. 增加 `/DEBUG:FULL`；
3. 增加 `/MAP:"...\work\server_19_x86_dbg.map"`。

命令由 `vcvars32.bat` 初始化后执行 HostX86 x86 `link.exe`（大输入时链接器自分派到 64 位版本）。日志 `work\link_19_dbg.log`。链接返回 0，输入仍含 r54h 的 83 个隔离 stub（31 个 GCSDK/ImageLoader + 52 个 Steam/jpeg/png）与 21 个重复定义 `/FORCE:MULTIPLE` 处理，因此这不是官方 2019 二进制，只是语义/符号参考。

## 二、产物（本工作区 `work\`）

| 文件 | 大小 | 说明 |
|---|---:|---|
| `server_19_x86_dbg.dll` | 15.02 MB | x86 DLL，Machine 0x14C，ImageBase 0x10000000 |
| `server_19_x86_dbg.pdb` | 156.14 MB | `/DEBUG:FULL` 生成，PE 内有 CodeView(debug type 2) |
| `server_19_x86_dbg.map` | 28.37 MB | 199,695 行，含 Publics by Value + Static symbols |
| `server_19_x86_symbols.csv` | — | 从 map 抽出的 `.text` 符号（122,830 行） |
| `link_19_dbg.rsp` / `link_19_dbg.log` | — | 重链接输入与日志 |

符号 CSV 列：`va,rva,symbol,object,flags,section,section_offset`。`object` 形如 `r54_serverobjs:cs_gamerules.cpp.obj`、`r53_tier0:logging.cpp.obj`，可直接按源对象过滤。

## 三、初步统计与边界

- map 的 `.text`（section 0001）符号：**122,830**；其中 `r54_serverobjs:`（19 源码 server 工程对象）**89,226**，去重 VA **87,828**；剔掉 `generated_proto` 后 **71,988** 行。
- 全库对象数 1,246（含静态库/CRT），顶层对象组：`r54_serverobjs` 89,226、`r53_protobuf` 9,422、`r53_suppl2` 4,037、`libucrt` 3,937、`vgui_controls` 3,466、`libcpmt` 3,120、`r53_tier0` 1,606、`r54_vstdlib` 1,426、`tier1` 1,212、`LIBCMT` 723 等。
- 这里的 122,830 是 map 的符号行，不等于 23 侧 v3 的 21,959 个 prologue 函数头；19 对象里含模板实例、局部标签/别名、静态库与 x86 特有展开，做函数级匹配前需要先按 PDB 函数记录或“唯一 f 符号 + 地址区间”清洗，不能直接拿数量对齐。
- 19 源码树内 `game\server\Release_csgo\vc143.pdb` 是前序工作的构建中间物（不是官方 PDB），本次未使用。

## 四、下一步

1. 从 PDB 的函数记录（或 map 的 `f` 符号 + 地址区间）生成 2019 侧函数表：名、VA、大小、所属 obj。
2. 与 23 `server.dll` 的函数切分做匹配（优先字符串 xref/常量特征，再做 normalized hash/基本块结构），产出相同/改变/新增/删除四类清单。
3. 修改 2019 源码时以“对象文件 + 函数名”定位源文件，不再靠字符串猜。
