# instar 成品与源码对应清单（Release Manifest）

本文件记录**源码版本与可下载成品之间的确切对应关系**，用于满足 AGPL-3.0 关于"分发二进制时须同时提供对应源码"的义务，并供下载者校验成品真伪。

## 一、权威发布对（推荐下载）

| 项目 | 值 |
|---|---|
| 源码提交 | `0c61b667952c41b200f88638d91a3c3ce7b069e3` |
| 源码标签 | `v0.62` |
| 成品压缩包 | `instar-win64-v0.62-portable.zip` |
| ZIP SHA-256 | `ef3bdd1b2ea14edf052690b7dabdf69a63149656bcd2ba106ccc6fb67f2274d6` |
| ZIP 大小 | 23,876,124 字节 |
| 仓库地址 | https://github.com/cngaohong/instar |
| 源码标签地址 | https://github.com/cngaohong/instar/tree/v0.62 |
| 包内主程序 | `instar-win64/instar.exe` |
| 主程序 SHA-256 | `f027d853ec0888f226fe41f02e74c9e4074589396a8be70cf0c0c8240be258ed` |
| 主程序大小 | 2,017,277 字节 |
| 构建时间 | 2026-12-13 05:47:50 UTC（PE 头时间戳） |
| 编译器 | MinGW-W64 x86_64-posix-seh, GCC 13.1.0（随 Qt 6.8.3 `mingw1310_64` 提供） |
| Qt 版本 | 6.8.3 |
| 文件数 | 30（已排除全部 `.jys`/`.jhd` 出生档案） |

对应性证据：`build-qt/src/gui/instar.exe` 与成品包内 `instar-win64/instar.exe` 的 MD5 均为 `f15681b9d05ddc8cb34bffa40bbe5d60`，证明该成品由本仓库 `0c61b66` 的源码直接编译产出，未经第三方修改。

### v0.62 相对 v0.6.1 的变更

- **英文界面全量英文化**：I18n 映射表补 100+ 条中/英/梵条目；八强、六强、大运、行运、五支、YOGA、Jaimini、分盘等页面内动态生成的单元格与说明句，改为按界面语言现场生成，而不是依赖控件树遍历替换（`I18n::apply()` 覆盖不到表格单元格与非控件文字）。
- **地名与星宿名**：英文模式显示 `Beijing · China (Beijing Shi)`、`Ashwini / Magha / Anuradha` 等；内部存储仍保留中文原文，不影响存档与计算。
- **专名**：8 种岁差在英文模式显示 `Lahiri (Chitrapaksha)` 等西文名；`合盘` 统一为 `Synastry`；Jaimini 角色名与瑜伽说明增补英文版。
- **关于对话框**：显示 `v0.62`，并新增反馈邮箱 `546031617@qq.com`（中/英/梵三语）。
- **验证**：Qt 6.8.3 + MinGW 13.1.0 编译通过，`ctest` 15/15；英文模式逐页导出全部菜单/页签/下拉项/表头/单元格/树节点/状态栏文本，中文残留 0 条；中文模式复核无回退。

> 编译器由 v0.6.1 的 GCC 16.2.0（UCRT）改为 GCC 13.1.0（MSVCRT，POSIX 线程），原因是 Qt 6.8.3 官方 Windows 包仅提供 `mingw1310_64` 工具链，混用其它 MinGW 会因 ABI 不兼容导致链接失败。因此两个版本的 PE 字节哈希必然不同。

## 二、历史发布对（仅供溯源）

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

### v0.6.1 之前的构建（2026-12-12 20:19:13 UTC）

| 项目 | 值 |
|---|---|
| 主程序 SHA-256 | `df3c9fc26c718d8b7482559f64a6ff0580109e3cfe917aadcab9b7842951cca6` |
| MD5 | `7df1c14e6c5d3f83d93d22f0f6d753f3` |
| 大小 | 1,903,679 字节 |
| 构建时间 | 2026-12-12 20:19:13 UTC（PE 头时间戳） |
| 状态 | 其源代码文本已被后续重构覆盖，仓库中不保存该版本的源码快照 |

两个 0.6 版本之间的差异：20:19 版将路径查找逻辑内联在 `DataPath.cpp`/`EphemerisPath.cpp`；20:40 版将该逻辑抽取为公共模块 `PlatformPath`，并增加了对含中文/空格目录路径的支持。**两者功能等价，后者更健壮**。因 PE 头写入链接时间戳且源码文本已改变，二者的字节哈希不可能相同。

## 三、校验方法

下载成品后，用以下命令校验（Windows PowerShell）：

```powershell
Get-FileHash .\instar-win64-v0.62-portable.zip -Algorithm SHA256
```

将输出的哈希值与本清单第一节的 `ZIP SHA-256` 比对；也可解压后单独校验主程序：

```powershell
Get-FileHash .\instar-win64\instar.exe -Algorithm SHA256
```

若与 `主程序 SHA-256` 不一致，说明文件损坏或被篡改，请勿运行。

## 四、发布时的建议做法

1. 源码：本仓库（Public，AGPL-3.0），标签 `v0.62` 指向提交 `0c61b66`。
2. 成品：在 GitHub Release 中上传 `instar-win64-v0.62-portable.zip`，Release 说明中引用本清单的哈希值。
3. 不要上传任何 `.jys`/`.jhd` 出生档案——这类文件含真实姓名、出生时间与地点，属于个人隐私数据，已被 `.gitignore` 全局排除。
