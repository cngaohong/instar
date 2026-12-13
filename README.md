# instar（印星）· 印度占星 / 吠陀占星工作台（Jyotish · Vedic Astrology）

一个用 C++17 / Qt 6 编写的**离线印度占星（Indian astrology）/ 吠陀占星（Vedic astrology / Jyotish）桌面工作台**，可计算本命盘（Kundli / D1）、分盘（Varga）、Vimshottari 大运流年、星历与多种瑜伽组合，支持中文 / 英文 / 梵文界面，以及北印度式与南印度式排盘。适合印占学习者进行命盘分析、合盘比对与 Parashari / Jaimini 体系研究。

> 本项目因作者学习印占而制作，使用 WorkBuddy 辅助开发，首次发布于 2026 年 12 月。

## 功能

- **排盘**：D1 本命盘、分盘（Varga），北印度式 / 南印度式盘面，宫位悬浮提示
- **运势**：Vimshottari 大运时间线、流年（Gochara）行运盘与当前时刻明细
- **星历**：基于 Swiss Ephemeris 高精度星历数据（可选 Moshier 算法），支持连续日期查询
- **分析**：Shadbala 力量、Ashtakavarga（SAV/BAV）、YOGA 组合、Jaimini（Charakaraka / 星座相位 / Karaka 瑜伽）
- **合盘**：双人星盘比对
- **多语言**：中文、英文、梵文（天城体）动态切换；命令行 `--lang=zh|en|sa`
- **离线运行**：地名库与时区偏移表随程序分发，无需联网

## 技术栈

| 组件 | 版本 / 说明 |
|---|---|
| 语言 | C++17、C |
| 构建 | CMake ≥ 3.20、Ninja / MinGW-w64 |
| GUI | Qt 6（Widgets、PrintSupport），可选 `-DJYOTISH_BUILD_GUI=ON` |
| 星历 | Swiss Ephemeris（静态链接 libswe）+ `.se1` 高精度数据文件 |
| 数据 | `data/cities.csv` 地名库、`data/zone_offsets.csv` 时区表 |

## 构建

仅命令行核心（无需 Qt）：

```bash
cmake -S . -B build -G Ninja
cmake --build build
ctest --test-dir build --output-on-failure
```

含图形界面（需已安装 Qt 6 Widgets / PrintSupport）：

```bash
cmake -S . -B build-qt -G Ninja -DJYOTISH_BUILD_GUI=ON
cmake --build build-qt
```

Windows 便携版打包脚本见 `tools/deploy.py`。

## 使用

- 图形界面：`instar.exe`，双击运行；首次打开默认显示「此刻 · 北京」，可通过「文件 → 新建」输入出生资料，或打开 `.jys` / `.jhd` 星盘存档。
- 命令行：`jyotish-cli` 提供核心计算入口，详见 `--help`。
- 注意：**请不要把含真实个人信息的 `.jys` / `.jhd` 存档提交到公开仓库**（本项目 `.gitignore` 已默认排除）。

## 许可证

**本项目整体采用 AGPL-3.0-or-later（GNU Affero General Public License v3.0 或更新版本）**，完整条款见仓库根目录的 [LICENSE](LICENSE) 文件。

之所以采用 AGPL，是因为本项目静态链接了 **Swiss Ephemeris**（Astrodienst AG 版权所有）。Swiss Ephemeris 采用双许可模式（AGPL / 商业授权），其许可条款要求：选择 AGPL 路线时，整个软件项目须置于 AGPL 或兼容许可之下。作者据此选择 AGPL，使本项目可**免费开源**使用。

- Swiss Ephemeris 作者：Dieter Koch、Alois Treindl；版权归 Astrodienst AG。项目名称及作者名不得用于推广基于 Swiss Ephemeris 的衍生产品。
- 本项目保留 Swiss Ephemeris 的原始版权声明，见 `third_party/pyswisseph-2.10.3.2/libswe/LICENSE`。
- `data/cities.csv` 地名库为公开地理数据衍生，其来源数据集的许可请在使用前自行核验；如需商用分发，请先确认数据授权。

> 免责声明：本软件用于学习与研究，星盘计算结果不构成任何医疗、法律、财务或人生决策建议。软件按「原样」提供，不作任何明示或暗示的担保。
