# instar 成品与源码对应清单（Release Manifest）

本文件记录**源码版本与可下载成品之间的确切对应关系**，用于满足 AGPL-3.0 关于"分发二进制时须同时提供对应源码"的义务，并供下载者校验成品真伪。

## 一、权威发布对（推荐下载）

| 项目 | 值 |
|---|---|
| 源码提交 | `1e1d949e130754bf85d4fbe0062ff40d59dac49d` |
| 源码标签 | `v0.7` |
| 成品压缩包 | `instar-win64-v0.7-portable.zip` |
| ZIP SHA-256 | `5e3feaa9887b97646d6a4f92c24cd899e56697d88c99f4b8589191eb3196c428` |
| ZIP 大小 | 23,877,229 字节 |
| 仓库地址 | https://github.com/cngaohong/instar |
| 源码标签地址 | https://github.com/cngaohong/instar/tree/v0.7 |
| 包内主程序 | `instar-win64/instar.exe` |
| 主程序 SHA-256 | `2652c7695d4512346a7cb4e3298465232dca42a5f75f97465d898478f18fa4da` |
| 主程序大小 | 2,025,183 字节 |
| 构建时间 | 2026-12-18 10:31:50 UTC（PE 头时间戳） |
| 编译器 | MinGW-W64 x86_64-posix-seh, GCC 13.1.0（随 Qt 6.8.3 `mingw1310_64` 提供） |
| Qt 版本 | 6.8.3 |
| 文件数 | 29（已排除全部 `.jys`/`.jhd` 出生档案） |

对应性证据：`build-qt/src/gui/instar.exe`、成品目录与 zip 包内 `instar-win64/instar.exe` 三处 MD5 均为 `744557b32036f49650836e87eb53a588`，证明该成品由本仓库 `1e1d949` 的源码直接编译产出，未经第三方修改。

### v0.7 相对 v0.62 的变更

- **夏令时选项**：出生资料对话框"时区"区新增「夏令时 (+1 小时)」勾选框。时区偏移改用"标准时偏移 + 显式 DST 标志"的清晰语义；`.jys` 存档新增 `daylightSaving=0/1` 字段（旧存档无此字段时按 false 处理，向后兼容）；命令行新增 `--dst` 开关。根本原因：Qt 时区库不识别 1986 年中国夏令时（实测偏移仍为 +8），故必须提供手动勾选。以 1986-07-14 河南南阳盘验证：加 `--dst` 后世界时由 10:30 变为 09:30，上升由射手 250.6°（木星）变为天蝎 237.0°（火星），与 Parashara's Light 9 的差异根因得以消除。
- **右键行星设为上升（Graha Lagna）**：在星盘上右键任意行星，弹出「以此行星为上升排盘 · X」，以该行星恒星黄经作为上升点重排宫位，行星位置、出生资料、岁差均不变。空白处与行星右键菜单均常驻「恢复本命上升」入口——派生时可用、本命态灰显。下游分盘、YOGA、Jaimini、沙巴达等视图同步刷新。
- **版本号**：关于对话框与文案由 `0.62` 升至 `0.7`；新增菜单项补齐中/英/梵三语翻译。
- **验证**：Qt 6.8.3 + MinGW 13.1.0 编译通过，`ctest` 15/15；DST 勾选、存档往返、右键信号等测试新增并通过；成品目录试运行界面正常。

> 注意：旧存档 `.jys` 中静态保存的 `tzOffset=8` 不含夏令时；若需按 1986 年夏令时重排，请在对话框中重新勾选夏令时或用命令行 `--dst`，不要重复手动减 1 小时。

## 二、历史发布对（仅供溯源）

### v0.62（2026-12-13 05:47:50 UTC）

| 项目 | 值 |
|---|---|
| 源码提交 | `0c61b667952c41b200f88638d91a3c3ce7b069e3` |
| 源码标签 | `v0.62` |
| 成品压缩包 | `instar-win64-v0.62-portable.zip` |
| ZIP SHA-256 | `ef3bdd1b2ea14edf052690b7dabdf69a63149656bcd2ba106ccc6fb67f2274d6` |
| ZIP 大小 | 23,876,124 字节 |
| 源码标签地址 | https://github.com/cngaohong/instar/tree/v0.62 |
| 包内主程序 | `instar-win64/instar.exe` |
| 主程序 SHA-256 | `f027d853ec0888f226fe41f02e74c9e4074589396a8be70cf0c0c8240be258ed` |
| 主程序大小 | 2,017,277 字节 |
| 构建时间 | 2026-12-13 05:47:50 UTC（PE 头时间戳） |
| 编译器 | MinGW-W64 x86_64-posix-seh, GCC 13.1.0（随 Qt 6.8.3 `mingw1310_64` 提供） |
| Qt 版本 | 6.8.3 |
| 文件数 | 30（已排除全部 `.jys`/`.jhd` 出生档案） |

v0.62 变更摘要：英文界面全量英文化（I18n 映射表补 100+ 条；八强、六强、大运、行运、五支、YOGA、Jaimini、分盘等页内动态文案按界面语言现场生成）；地名与二十七宿用国际名；8 种岁差专名英文化；关于对话框显示 v0.62 并新增反馈邮箱。

### v0.6.1（2026-12-12 20:40:20 UTC）

| 项目 | 值 |
|---|---|
| 源码提交 | `81170088fcb6d5d00aa8a7967d50ddd80f48cdc4` |
| 源码标签 | `v0.6.1` |
| 成品压缩包 | `instar-win64-v0.6.1-portable.zip` |
| ZIP SHA-256 | `3b9eb49e893c6187564724f4ba60298bbdd7ecc96be28237a11c1bdf8caa827d` |
| 源码标签地址 | https://github.com/cngaohong/instar/tree/v0.6.1 |
| 主程序 SHA-256 | `d23c6c542f932dc618f0c3b7dd234f07de13cdae9e2dd2a4aacc4d7a98137205` |
| 主程序大小 | 1,909,837 字节 |
| 编译器 | MinGW-W64 x86_64-ucrt-posix-seh, GCC 16.2.0 |
| 文件数 | 63（已排除全部 `.jys`/`.jhd` 出生档案） |

编译器由 v0.6.1 的 GCC 16.2.0（UCRT）改为 GCC 13.1.0（MSVCRT，POSIX 线程），原因是 Qt 6.8.3 官方 Windows 包仅提供 `mingw1310_64` 工具链，混用其它 MinGW 会因 ABI 不兼容导致链接失败。因此两个版本的 PE 字节哈希必然不同。

## 三、校验方法

下载成品后，用以下命令校验（Windows PowerShell）：

```powershell
Get-FileHash .\instar-win64-v0.7-portable.zip -Algorithm SHA256
```

将输出的哈希值与本清单第一节的 `ZIP SHA-256` 比对；也可解压后单独校验主程序：

```powershell
Get-FileHash .\instar-win64\instar.exe -Algorithm SHA256
```

若与 `主程序 SHA-256` 不一致，说明文件损坏或被篡改，请勿运行。

## 四、发布时的建议做法

1. 源码：本仓库（Public，AGPL-3.0），标签 `v0.7` 指向提交 `1e1d949`。
2. 成品：在 GitHub Release 中上传 `instar-win64-v0.7-portable.zip`，Release 说明中引用本清单的哈希值。
3. 不要上传任何 `.jys`/`.jhd` 出生档案——这类文件含真实姓名、出生时间与地点，属于个人隐私数据，已被 `.gitignore` 全局排除。
