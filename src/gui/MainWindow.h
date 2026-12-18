#pragma once

#include <QDate>
#include <QMainWindow>
#include <QTime>

#include <string>
#include <vector>

#include "ChartWidget.h"
#include "DashaTimelineWidget.h"
#include "I18n.h"
#include "core/AshtakavargaCalculator.h"
#include "core/AstroTypes.h"
#include "core/DashaTimeline.h"
#include "core/DashaTransitAnalysis.h"
#include "core/ChartFile.h"
#include "core/JaiminiCalculator.h"
#include "core/Panchanga.h"
#include "core/YogaCalculator.h"

class QAction;
class QActionGroup;
class QWidget;
class QComboBox;
class QDateEdit;
class QLabel;
class QMenu;
class QPainter;
class QPushButton;
class QPoint;
class QRectF;
class QSpinBox;
class QTabWidget;
class QToolBar;
class QTableWidget;
class QTimer;
class QTreeWidget;
class QWidget;

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(const std::string& ephemerisPath = std::string(),
                        const std::string& dataPath = std::string(),
                        QWidget* parent = nullptr);

    // 启动时直接选中指定分盘（例如 9 = Navamsha）；不支持的分盘会被忽略。
    void setInitialVarga(int division);
    void setReferenceDate(const QDate& date);
    void showShadbalaTab();
    void showAshtakavargaTab();
    void showTransitTab();
    void showDashaTab();
    void showEphemerisTab();
    void showYogaTab();
    void showJaiminiTab();
    void showSynastryTab();
    void showAnnualTab();
    // 回到本命盘：从流年 / 合盘等页面切回行星页，并把分盘拉回 D1。
    void showNatalTab();
    // 帮助 → 推荐书籍：深蓝星空底的书单窗口。
    void showBookList();
    void openBirthDialog();
    // 启动参数：排盘方向与界面语言，便于脚本截图与回归验证。
    void setChartStyleByName(const QString& name);
    void setLanguageByName(const QString& name);

    // 星盘文件：打开 / 导入（.jhd / .xml / .jys）与保存。
    void openChart();
    void importChart();
    bool saveChart();
    bool saveChartAs();
    bool exportJhd();

    // 打印当前星盘（星盘图 + 行星位置表）。
    void printChart();
    // 按地名（中英文均可）设定出生地并重算；找不到时返回 false。
    bool setPlaceByName(const QString& name);
    void setAyanamsaByName(const QString& key);

private slots:
    void calculateChart();
    // 依据当前 natalChart_ 刷新所有下游视图（本命盘与派生盘共用）。
    void refreshChartViews();
    void updateVarga();
    void updateTransit();

private:
    void buildMenus();
    // 菜单栏下面的一行图标工具栏（新建 / 打开 / 保存 / 流年 / 合盘 / 打印）。
    void buildToolBar();
    // 打印版面绘制（打印 / PDF / 开发用 PNG 共用同一套排版）。
    void paintChartSheet(QPainter& painter, const QRectF& page, int dpi);
    void updateShadbala();
    void updateAshtakavarga();
    void updateDashaTimeline();
    void setVarga(int division);
    void setAyanamsa(int ayanamsaId);
    void syncAyanamsaMenu();
    void updateEphemeris();
    void applyRecord(const jyotish::ChartRecord& record, const QString& path);
    void updateInfoBar();
    void promptReferenceDate();
    QString vargaInfoText() const;
    double referenceJulianDay() const;

    // 0.6 新增页面与交互
    void refreshYogaMenu();
    void updateYoga();
    void updateJaimini();
    void updateSynastry();
    void updateAnnual();
    void updateCurrentEphemeris();
    // 流年：按参考时刻计算九曜行运，叠加到星盘外圈。
    void updateTransitOverlay();
    // 按当前跨度（十年/年/月/日/小时/分钟）前后移动参考时刻。
    void stepTransitDate(int steps);
    // 连点 ▶ 三下：按当前跨度自动前进一格（间隔跟跨度挂钩），直到再点一下或改用其它入口。
    void startTransitAutoRun();
    void stopTransitAutoRun();
    // 自动运行节拍：十年 5s、年 3s、月 3s、日 2s、小时/分钟 1s。
    int transitAutoIntervalMs() const;
    // 任意时刻的五级大运链（大运 → 中运 → 小运 → 微运 → 瞬运）。
    std::vector<jyotish::DashaPeriod> dashaChainAt(double julianDay) const;
    // 左右分栏比例（按当前页签与排盘样式决定左栏宽度）。
    void applySplitterSizes();
    // 统一的页签切换入口（流年页会把其它页签隐起，切换前先恢复）。
    void focusDataPage(QWidget* page);
    void applyCurrentLanguage(I18n::Language language);
    void openSecondChart();
    void enterSecondChart();
    void showChartContextMenu(const QPoint& globalPos);
    // 星盘上右键行星：以该行星的恒星黄经作为上升点重新排盘（Graha Lagna）。
    void showPlanetContextMenu(jyotish::Planet planet, const QPoint& globalPos);
    void setPlanetAsAscendant(jyotish::Planet planet);
    void restoreNatalAscendant();

    // 出生资料（由出生资料对话框编辑）
    jyotish::BirthData birthData_;
    QString placeLabel_;
    QString timezoneId_;
    QString chartName_;
    QString currentFilePath_;

    QLabel* infoLabel_ = nullptr;
    QTableWidget* planetTable_ = nullptr;
    QTableWidget* shadbalaTable_ = nullptr;
    QTabWidget* dataTabs_ = nullptr;
    ChartWidget* chartWidget_ = nullptr;
    class QSplitter* splitter_ = nullptr;
    QToolBar* toolBar_ = nullptr;
    // 菜单与工具栏共用的动作，保证两处状态、快捷键与文案始终一致。
    QAction* newAction_ = nullptr;
    QAction* openAction_ = nullptr;
    QAction* saveAction_ = nullptr;
    QAction* printAction_ = nullptr;
    QAction* natalAction_ = nullptr;
    QAction* annualAction_ = nullptr;
    QAction* synastryAction_ = nullptr;
    QAction* ephemerisAction_ = nullptr;
    QActionGroup* vargaGroup_ = nullptr;
    QActionGroup* ayanamsaGroup_ = nullptr;
    QActionGroup* languageGroup_ = nullptr;
    QMenu* yogaMenu_ = nullptr;
    int currentVarga_ = 1;

    // 八强（Ashtakavarga）视图
    QWidget* avPage_ = nullptr;
    QComboBox* avReferenceCombo_ = nullptr;
    QTableWidget* avTable_ = nullptr;
    QLabel* avNote_ = nullptr;
    jyotish::AshtakavargaReport avReport_;
    bool avReady_ = false;

    // 运势（大运主星点数 + 行运吉凶）视图
    QWidget* transitPage_ = nullptr;
    QDateEdit* transitDateEdit_ = nullptr;
    QLabel* transitSummary_ = nullptr;
    QTableWidget* dashaTable_ = nullptr;
    QTableWidget* transitTable_ = nullptr;
    jyotish::DashaTransitReport transitReport_;
    bool transitReady_ = false;

    // 大运时间轴（三层 Vimshottari）视图
    QWidget* dashaPage_ = nullptr;
    QLabel* dashaSummary_ = nullptr;
    DashaTimelineWidget* dashaTimelineWidget_ = nullptr;
    QTreeWidget* dashaTree_ = nullptr;
    jyotish::DashaTimelineReport dashaTimeline_;
    bool dashaReady_ = false;

    // 星历页：五支 + 逐日行星星历
    QWidget* ephemerisPage_ = nullptr;
    QTableWidget* panchangaTable_ = nullptr;
    QLabel* panchangaNote_ = nullptr;
    QTableWidget* ephemerisTable_ = nullptr;
    // 起始日期用年/月/日三个输入框：任意年份都能直接敲（QDateEdit 的下限会把年份截掉）。
    QSpinBox* epheYearSpin_ = nullptr;
    QSpinBox* epheMonthSpin_ = nullptr;
    QSpinBox* epheDaySpin_ = nullptr;
    QSpinBox* epheDaysSpin_ = nullptr;
    jyotish::PanchangaReport panchanga_;

    QDate epheStartDate() const;
    void setEpheStartDate(const QDate& date);
    void syncEpheDayRange();

    jyotish::NatalChart natalChart_;
    // 以行星为上升的派生盘：保存原始本命盘以便恢复，并记录作为上升的行星。
    jyotish::NatalChart natalChartOriginal_;
    bool grahaLagnaActive_ = false;
    jyotish::Planet grahaLagnaPlanet_ = jyotish::Planet::Sun;
    std::string ephemerisPath_;
    std::string dataPath_;
    bool chartReady_ = false;
    bool highPrecisionEphemeris_ = false;
    // 星历起始日期默认跟随出生日；用户自己改过之后就不再跟着跑。
    bool epheFollowBirth_ = false;

    // 0.6：星历拆成五支 / 当前星历 / 查询三页。
    QTabWidget* epheTabs_ = nullptr;
    QTableWidget* currentEpheTable_ = nullptr;

    // 0.6：YOGA、Jaimini、合盘、流年。
    QWidget* yogaPage_ = nullptr;
    QTableWidget* yogaTable_ = nullptr;
    jyotish::YogaReport yogaReport_;
    QWidget* jaiminiPage_ = nullptr;
    QTableWidget* jaiminiTable_ = nullptr;
    jyotish::JaiminiReport jaiminiReport_;
    QWidget* synastryPage_ = nullptr;
    QTableWidget* synastryTable_ = nullptr;
    QLabel* synastryNote_ = nullptr;
    QWidget* annualPage_ = nullptr;
    // 流年页：左侧跨度竖条 + 右侧五级大运表 / 行运表。
    QWidget* transitBar_ = nullptr;
    QLabel* transitBarDate_ = nullptr;
    QLabel* annualRefLabel_ = nullptr;
    QTableWidget* annualDashaTable_ = nullptr;
    QTableWidget* annualTransitTable_ = nullptr;
    QDate transitRefDate_;   // 流年参考日期；无效时按今天
    QTime transitRefTime_;   // 流年参考时刻；无效时沿用出生钟点
    int transitStep_ = 1;    // 0 = 十年, 1 = 年, 2 = 月, 3 = 日
    QPushButton* transitNowButton_ = nullptr;  // 竖条「当前」：勾选即实时跟随
    QTimer* transitLiveTimer_ = nullptr;       // 实时跟随的秒级心跳
    bool transitLive_ = false;
    QPushButton* transitPrevButton_ = nullptr;
    QPushButton* transitNextButton_ = nullptr;
    QLabel* transitAutoLabel_ = nullptr;       // 自动运行提示（自动时出现）
    QTimer* transitAutoTimer_ = nullptr;       // 自动步进：每 5 秒前进一格
    bool transitAuto_ = false;
    int nextStreak_ = 0;                       // ▶ 连击计数
    qint64 lastNextClickMs_ = 0;               // 上一次点 ▶ 的时刻（毫秒）
    jyotish::NatalChart secondChart_;
    bool secondChartReady_ = false;
};
