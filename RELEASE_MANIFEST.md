# instar 成品与源码对应清单（Release Manifest）

本文件记录**源码版本与可下载成品之间的确切对应关系**，用于满足 AGPL-3.0 关于"分发二进制时须同时提供对应源码"的义务，并供下载者校验成品真伪。

## 一、权威发布对（推荐下载）

| 项目 | 值 |
|---|---|
| 源码提交 | `81170088fcb6d5d00aa8a7967d50ddd80f48cdc4` |
| 源码标签 | `v0.6.1` |
| 成品压缩包 | `instar-win64-v0.6.1-portable.zip` |
| ZIP SHA-256 | `3b9eb49e893c6187564724f4ba60298bbdd7ecc96be28237a11c1bdf8caa827d` |
| 仓库地址 | https://github.com/cngaohong/instar |
| 源码标签地址 | https://github.com/cngaohong/instar/tree/v0.6.1 |
| 包内主程序 | `instar.exe` |
| 主程序 SHA-256 | `d23c6c542f932dc618f0c3b7dd234f07de13cdae9e2dd2a4aacc4d7a98137205` |
| 主程序大小 | 1,909,837 字节 |
| 构建时间 | 2026-12-12 20:40:20 UTC（PE 头时间戳） |
| 编译器 | MinGW-W64 x86_64-ucrt-posix-seh, GCC 16.2.0 |
| Qt 版本 | 6.8.3 |
| 文件数 | 63（已排除全部 `.jys`/`.jhd` 出生档案） |

对应性证据：`build-qt/src/gui/instar.exe` 与 `dist/instar-win64/instar.exe` 的 MD5 均为 `802abb541d67880ea727581c264c445e`，证明该成品由本仓库当前源码直接编译产出，未经第三方修改。

## 二、历史成品（2026-12-12 20:19，仅供溯源）

| 项目 | 值 |
|---|---|
| 主程序 SHA-256 | `df3c9fc26c718d8b7482559f64a6ff0580109e3cfe917aadcab9b7842951cca6` |
| MD5 | `7df1c14e6c5d3f83d93d22f0f6d753f3` |
| 大小 | 1,903,679 字节 |
| 构建时间 | 2026-12-12 20:19:13 UTC（PE 头时间戳） |
| 状态 | 其源代码文本已被后续重构覆盖，仓库中不保存该版本的源码快照 |

两个主程序的功能差异：20:19 版将路径查找逻辑内联在 `DataPath.cpp`/`EphemerisPath.cpp`；20:40 版（本仓库）将该逻辑抽取为公共模块 `PlatformPath`，并增加了对含中文/空格目录路径的支持。**两者功能等价，后者更健壮**。因 PE 头写入链接时间戳，且源码文本已改变，二者的字节哈希不可能相同。

## 三、校验方法

下载成品后，用以下命令校验（Windows PowerShell）：

```powershell
Get-FileHash .\instar-win64-v0.6.1-portable.zip -Algorithm SHA256
```

将输出的哈希值与本清单第一节的 `ZIP SHA-256` 比对。若不一致，说明文件损坏或被篡改，请勿运行。

## 四、发布时的建议做法

1. 源码：本仓库（Public，AGPL-3.0），标签 `v0.6.1` 指向提交 `8117008`。
2. 成品：在 GitHub Release 中上传 `instar-win64-v0.6.1-portable.zip`，Release 说明中引用本清单的哈希值。
3. 不要上传任何 `.jys`/`.jhd` 出生档案——这类文件含真实姓名、出生时间与地点，属于个人隐私数据，已被 `.gitignore` 全局排除。
