#include "MainWindow.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <exception>
#include <iterator>
#include <vector>

#include <QAbstractItemView>
#include <QAction>
#include <QActionGroup>
#include <QButtonGroup>
#include <QColor>
#include <QComboBox>
#include <QDate>
#include <QDateEdit>
#include <QGuiApplication>
#include <QDialog>
#include <QFileDialog>
#include <QFileInfo>
#include <QDialogButtonBox>
#include <QFont>
#include <QFormLayout>
#include <QFrame>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QIcon>
#include <QKeySequence>
#include <QLabel>
#include <QLinearGradient>
#include <QRadialGradient>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QPageLayout>
#include <QPageSize>
#include <QPainter>
#include <QPainterPath>
#include <QPixmap>
#include <QPrintDialog>
#include <QPrinter>
#include <QPushButton>
#include <QRegion>
#include <QScreen>
#include <QSignalBlocker>
#include <QStatusBar>
#include <QToolBar>
#include <QStringList>
#include <QSpinBox>
#include <QSplitter>
#include <QTableWidget>
#include <QTabWidget>
#include <QDateTime>
#include <QTimer>
#include <QTime>
#include <QTimeZone>
#include <QTreeWidget>
#include <QVBoxLayout>
#include <QWidget>

#include "BirthDataDialog.h"
#include "DashaTimelineWidget.h"
#include "Theme.h"
#include "core/AshtakavargaCalculator.h"
#include "core/Ayanamsa.h"
#include "core/Coordinate.h"
#include "core/DateTimeUtils.h"
#include "core/DashaTimeline.h"
#include "core/VimshottariDasha.h"
#include "core/DashaTransitAnalysis.h"
#include "core/Nakshatra.h"
#include "core/PlaceDatabase.h"
#include "core/VargaCalculator.h"
#include "core/ShadbalaCalculator.h"
#include "core/VedicCalculator.h"

namespace {

QString planetChineseName(jyotish::Planet planet) {
    switch (planet) {
        case jyotish::Planet::Sun: return I18n::tr(QString::fromUtf8("太阳"));
        case jyotish::Planet::Moon: return I18n::tr(QString::fromUtf8("月亮"));
        case jyotish::Planet::Mercury: return I18n::tr(QString::fromUtf8("水星"));
        case jyotish::Planet::Venus: return I18n::tr(QString::fromUtf8("金星"));
        case jyotish::Planet::Mars: return I18n::tr(QString::fromUtf8("火星"));
        case jyotish::Planet::Jupiter: return I18n::tr(QString::fromUtf8("木星"));
        case jyotish::Planet::Saturn: return I18n::tr(QString::fromUtf8("土星"));
        case jyotish::Planet::Rahu: return I18n::tr(QString::fromUtf8("罗睺"));
        case jyotish::Planet::Ketu: return I18n::tr(QString::fromUtf8("计都"));
        case jyotish::Planet::Ascendant: return I18n::tr(QString::fromUtf8("上升"));
    }
    return QString();
}

// 二十七宿名称：英文/梵文模式用梵名转写（Ashwini…），中文模式用中文宿名。
QString nakshatraNameForLang(int index) {
    const jyotish::NakshatraInfo& info = jyotish::Nakshatra::info(index);
    if (I18n::language() == I18n::Language::Chinese) {
        return QString::fromUtf8(info.chinese);
    }
    return QString::fromUtf8(info.sanskrit);
}

// 岁差名称：英文/梵文模式用西文名（Lahiri (Chitrapaksha)…），中文模式用中文名。
QString ayanamsaNameForLang(jyotish::Ayanamsa ayanamsa) {
    const jyotish::AyanamsaInfo& info = jyotish::ayanamsaInfo(ayanamsa);
    if (I18n::language() == I18n::Language::Chinese) {
        return QString::fromUtf8(info.chinese);
    }
    return QString::fromUtf8(info.name);
}

// 八强页的行标签（太阳 / Moon …）：中文用宿名表里的中文名，其它语言用拉丁名。
QString ashtakaSourceName(int index) {
    if (I18n::language() == I18n::Language::Chinese) {
        return QString::fromStdString(jyotish::AshtakavargaCalculator::sourceName(index));
    }
    return QString::fromStdString(jyotish::AshtakavargaCalculator::sourceLatinName(index));
}

// 后半段定义，这里先声明：构造函数里的星盘点选提示要用。
QString signNameCn(int sign);

// 大运链的缩写写法：Ve-Ra-Su-Ve-Sa，与纸质盘圆心一致。
QString dashaAbbreviation(jyotish::Planet planet) {
    switch (planet) {
        case jyotish::Planet::Sun: return "Su";
        case jyotish::Planet::Moon: return "Mo";
        case jyotish::Planet::Mars: return "Ma";
        case jyotish::Planet::Mercury: return "Me";
        case jyotish::Planet::Jupiter: return "Ju";
        case jyotish::Planet::Venus: return "Ve";
        case jyotish::Planet::Saturn: return "Sa";
        case jyotish::Planet::Rahu: return "Ra";
        case jyotish::Planet::Ketu: return "Ke";
        default: return "As";
    }
}

// 五级大运的名称：大运 / 中运 / 小运 / 微运 / 瞬运。
QString dashaLevelName(int level) {
    switch (level) {
        case 0: return I18n::tr(QStringLiteral("大运"));
        case 1: return I18n::tr(QStringLiteral("中运"));
        case 2: return I18n::tr(QStringLiteral("小运"));
        case 3: return I18n::tr(QStringLiteral("微运"));
        case 4: return I18n::tr(QStringLiteral("瞬运"));
        default: return QString();
    }
}

// ── 工具栏图标 ────────────────────────────────────────────────────────
// 全部用 QPainter 现画：不依赖外部图片、跟着主题墨色走，高 DPI 下按
// devicePixelRatio 生成位图，缩放后依旧清晰。
QIcon toolIcon(const QString& kind, qreal dpr) {
    constexpr int kGrid = 24;
    QPixmap pixmap(qRound(kGrid * dpr), qRound(kGrid * dpr));
    pixmap.setDevicePixelRatio(dpr);
    pixmap.fill(Qt::transparent);

    QPainter p(&pixmap);
    p.setRenderHint(QPainter::Antialiasing, true);
    const QColor ink(35, 63, 89);
    const QColor accent(24, 132, 73);
    const QColor paper(214, 236, 253);
    QPen pen(ink, 1.6);
    pen.setCapStyle(Qt::RoundCap);
    pen.setJoinStyle(Qt::RoundJoin);
    p.setPen(pen);
    p.setBrush(Qt::NoBrush);

    if (kind == QLatin1String("new")) {
        // 一页纸 + 右下角的绿色加号。
        p.drawRoundedRect(QRectF(4.5, 3.0, 12.0, 15.0), 1.8, 1.8);
        p.drawLine(QPointF(7.5, 7.5), QPointF(13.5, 7.5));
        p.drawLine(QPointF(7.5, 10.5), QPointF(13.5, 10.5));
        p.setPen(QPen(accent, 2.2, Qt::SolidLine, Qt::RoundCap));
        p.drawLine(QPointF(17.5, 13.0), QPointF(17.5, 20.0));
        p.drawLine(QPointF(14.0, 16.5), QPointF(21.0, 16.5));
    } else if (kind == QLatin1String("open")) {
        // 打开的文件夹：外壳 + 折角 + 一点纸色。
        QPainterPath folder;
        folder.moveTo(2.5, 19.5);
        folder.lineTo(2.5, 7.0);
        folder.lineTo(9.0, 7.0);
        folder.lineTo(11.0, 9.5);
        folder.lineTo(21.5, 9.5);
        folder.lineTo(21.5, 19.5);
        folder.closeSubpath();
        p.setBrush(QBrush(paper));
        p.drawPath(folder);
        p.setBrush(Qt::NoBrush);
        p.drawLine(QPointF(2.5, 13.0), QPointF(21.5, 13.0));
    } else if (kind == QLatin1String("save")) {
        // 软盘：外框 + 上方滑盖 + 下方标签。
        p.setBrush(QBrush(paper));
        p.drawRoundedRect(QRectF(3.5, 3.5, 17.0, 17.0), 2.0, 2.0);
        p.setBrush(Qt::NoBrush);
        p.drawRect(QRectF(8.0, 3.5, 8.0, 5.5));
        p.drawRect(QRectF(7.0, 13.5, 10.0, 7.0));
    } else if (kind == QLatin1String("annual")) {
        // 流年：阴阳鱼（太极）——暗半盘配反色鱼眼，取「日往月来、周而复始」。
        // 先铺盘面色，再把暗色鱼身整块画上去，浅盘、深盘底都不会露透明。
        const QRectF rim(3.0, 3.0, 18.0, 18.0);
        p.setPen(Qt::NoPen);
        p.setBrush(QBrush(paper));
        p.drawEllipse(rim);
        QPainterPath fish;
        fish.moveTo(12.0, 3.0);
        fish.arcTo(rim, 90.0, 180.0);                              // 左半圆：顶 → 底
        fish.arcTo(QRectF(7.5, 12.0, 9.0, 9.0), 270.0, 180.0);     // 下鱼身：底 → 心
        fish.arcTo(QRectF(7.5, 3.0, 9.0, 9.0), 270.0, -180.0);     // 上鱼身：心 → 顶
        fish.closeSubpath();
        p.setBrush(QBrush(ink));
        p.drawPath(fish);
        p.setBrush(QBrush(paper));                                  // 暗鱼里的白眼
        p.drawEllipse(QPointF(12.0, 7.5), 1.6, 1.6);
        p.setBrush(QBrush(ink));                                    // 白鱼里的黑眼
        p.drawEllipse(QPointF(12.0, 16.5), 1.6, 1.6);
        p.setPen(QPen(ink, 1.5));
        p.setBrush(Qt::NoBrush);
        p.drawEllipse(rim);
    } else if (kind == QLatin1String("synastry")) {
        // 合盘：两个相交的圆，交叠处淡淡填色。
        p.setBrush(QBrush(QColor(198, 220, 243, 150)));
        p.drawEllipse(QPointF(9.0, 12.0), 6.4, 6.4);
        p.drawEllipse(QPointF(15.0, 12.0), 6.4, 6.4);
        p.setBrush(Qt::NoBrush);
    } else if (kind == QLatin1String("natal")) {
        // 本命盘：盘坐的人形剪影——「本命」即此身。头、双肩、两膝铺开，
        // 中间留出盘腿的凹陷，小尺寸下也能看出是坐着的人而不是棋子。
        p.setPen(Qt::NoPen);
        p.setBrush(QBrush(ink));
        // 盘腿：两膝向左右铺到盘边，中间是交叠的腿窝——底盘一定要比躯干宽很多，
        // 22 px 下才不会被看成一枚棋子。
        QPainterPath legs;
        legs.moveTo(2.2, 18.8);
        legs.cubicTo(2.0, 15.4, 3.6, 12.8, 6.6, 12.6);              // 左膝
        legs.cubicTo(9.0, 12.4, 10.6, 14.4, 12.0, 14.4);
        legs.cubicTo(13.4, 14.4, 15.0, 12.4, 17.4, 12.6);           // 右膝
        legs.cubicTo(20.4, 12.8, 22.0, 15.4, 21.8, 18.8);
        legs.cubicTo(15.4, 21.4, 8.6, 21.4, 2.2, 18.8);
        legs.closeSubpath();
        p.drawPath(legs);
        // 躯干：肩稍宽、腰略收，顶在腿窝上。
        QPainterPath torso;
        torso.moveTo(8.0, 14.8);
        torso.cubicTo(7.5, 12.2, 7.9, 9.4, 9.0, 7.8);
        torso.cubicTo(9.6, 6.9, 10.6, 6.5, 12.0, 6.5);
        torso.cubicTo(13.4, 6.5, 14.4, 6.9, 15.0, 7.8);
        torso.cubicTo(16.1, 9.4, 16.5, 12.2, 16.0, 14.8);
        torso.closeSubpath();
        p.drawPath(torso);
        p.drawEllipse(QPointF(12.0, 4.3), 2.25, 2.25);              // 头
        p.setPen(pen);
        p.setBrush(Qt::NoBrush);
    } else if (kind == QLatin1String("ephemeris")) {
        // 星历查询：日历——四枚装订环、深色表头、日期网格。
        QPainterPath sheet;
        sheet.addRoundedRect(QRectF(3.0, 5.0, 18.0, 16.0), 2.2, 2.2);
        p.setPen(Qt::NoPen);
        p.setBrush(QBrush(paper));
        p.drawPath(sheet);
        p.save();
        p.setClipPath(sheet);
        p.setBrush(QBrush(ink));
        p.drawRect(QRectF(3.0, 5.0, 18.0, 4.2));                    // 表头
        p.restore();
        p.setPen(QPen(ink, 2.0, Qt::SolidLine, Qt::RoundCap));
        for (const double x : {6.4, 10.2, 13.8, 17.6}) {
            p.drawLine(QPointF(x, 2.6), QPointF(x, 6.6));           // 装订环
        }
        p.setPen(Qt::NoPen);
        p.setBrush(QBrush(ink));
        for (int row = 0; row < 3; ++row) {
            for (int col = 0; col < 4; ++col) {
                p.drawRoundedRect(
                    QRectF(5.6 + col * 3.6, 11.2 + row * 3.3, 2.5, 2.5), 0.6, 0.6);
            }
        }
        p.setPen(QPen(ink, 1.5));
        p.setBrush(Qt::NoBrush);
        p.drawPath(sheet);
    } else if (kind == QLatin1String("print")) {
        // 打印机：上面的进纸、机身、下面吐出的纸。
        p.drawRect(QRectF(7.0, 2.5, 10.0, 5.0));
        p.setBrush(QBrush(paper));
        p.drawRoundedRect(QRectF(2.5, 7.5, 19.0, 8.5), 1.6, 1.6);
        p.setBrush(QBrush(Qt::white));
        p.drawRect(QRectF(7.0, 13.5, 10.0, 7.0));
        p.setBrush(Qt::NoBrush);
        p.drawLine(QPointF(14.5, 10.0), QPointF(18.5, 10.0));
    }
    p.end();
    return QIcon(pixmap);
}

// ── 推荐书籍 ──────────────────────────────────────────────────────────
// 深蓝星空底的读书单：夜空渐变 + 固定种子的星点（每次打开都是同一片星空）
// + 几颗带十字光晕的亮星，文字与分隔线叠在星图上。
class BookListDialog : public QDialog {
public:
    explicit BookListDialog(QWidget* parent) : QDialog(parent) {
        setObjectName("bookListDialog");
        setWindowTitle(I18n::tr(QStringLiteral("推荐书籍")));
        setModal(true);
        setMinimumSize(540, 316);
        resize(620, 352);

        auto* layout = new QVBoxLayout(this);
        layout->setContentsMargins(44, 34, 44, 24);
        layout->setSpacing(0);

        auto* eyebrow = new QLabel(I18n::tr(QStringLiteral("吠陀占星 · 推荐读物")), this);
        eyebrow->setStyleSheet("color:#93b2dd; background:transparent;");
        layout->addWidget(eyebrow);

        auto* title = new QLabel(I18n::tr(QStringLiteral("推荐书籍")), this);
        QFont titleFont = font();
        titleFont.setPointSizeF(titleFont.pointSizeF() + 10.0);
        titleFont.setBold(true);
        title->setFont(titleFont);
        title->setStyleSheet("color:#f6e2ae; background:transparent;");
        layout->addSpacing(6);
        layout->addWidget(title);

        auto* rule = new QFrame(this);
        rule->setFixedHeight(1);
        rule->setStyleSheet("background:qlineargradient(x1:0, y1:0, x2:1, y2:0,"
                            " stop:0 #f6e2ae, stop:0.5 #4d6ea6, stop:1 transparent);");
        layout->addSpacing(14);
        layout->addWidget(rule);
        layout->addSpacing(20);

        // 三本书照录英文原名：编号用金色，书名用近白色。
        const QStringList books = {
            QStringLiteral("Brihat Parasara Hora Sastra"),
            QStringLiteral("The Brihat Jataka by Varaha Mihira"),
            QStringLiteral("Essentials of Vedic Astrology by Komilla Sutton"),
        };
        QString html = QStringLiteral("<div>");
        for (int i = 0; i < books.size(); ++i) {
            html += QStringLiteral("<p style='margin:0 0 18px 0;'>"
                                   "<span style='color:#f6e2ae; font-size:11pt;"
                                   " font-weight:bold;'>%1</span>"
                                   "<span style='color:#eaf1ff; font-size:13pt;'>"
                                   "&nbsp;&nbsp;%2</span></p>")
                        .arg(QStringLiteral("%1").arg(i + 1, 2, 10, QLatin1Char('0')),
                             books.at(i).toHtmlEscaped());
        }
        html += QStringLiteral("</div>");
        auto* list = new QLabel(html, this);
        list->setTextFormat(Qt::RichText);
        list->setWordWrap(true);
        list->setStyleSheet("background:transparent;");
        layout->addWidget(list);

        layout->addStretch(1);
        auto* close = new QPushButton(I18n::tr(QStringLiteral("关闭")), this);
        close->setCursor(Qt::PointingHandCursor);
        close->setStyleSheet(
            "QPushButton { background:#22376b; color:#eaf1ff; border:1px solid #4a6ea8;"
            " border-radius:6px; padding:6px 26px; }"
            "QPushButton:hover { background:#2d4a88; border-color:#6f96cf; }");
        connect(close, &QPushButton::clicked, this, &QDialog::accept);
        auto* row = new QHBoxLayout();
        row->addStretch(1);
        row->addWidget(close);
        layout->addSpacing(8);
        layout->addLayout(row);
    }

protected:
    void paintEvent(QPaintEvent* event) override {
        Q_UNUSED(event);
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing, true);

        // 夜空：左上深靛 → 右侧墨蓝 → 底边近黑。
        QLinearGradient sky(0.0, 0.0, width() * 0.35, height());
        sky.setColorAt(0.00, QColor(12, 18, 46));
        sky.setColorAt(0.45, QColor(21, 34, 74));
        sky.setColorAt(0.80, QColor(13, 22, 52));
        sky.setColorAt(1.00, QColor(6, 9, 24));
        p.fillRect(rect(), sky);

        // 一团很淡的星云，免得整片死平。
        QRadialGradient nebula(QPointF(width() * 0.78, height() * 0.20), width() * 0.55);
        nebula.setColorAt(0.0, QColor(88, 126, 210, 44));
        nebula.setColorAt(0.6, QColor(60, 84, 160, 16));
        nebula.setColorAt(1.0, QColor(0, 0, 0, 0));
        p.fillRect(rect(), nebula);

        // 星点：固定种子，每次打开都是同一片星空。
        quint32 seed = 20261212u;
        auto next = [&seed]() {
            seed = seed * 1664525u + 1013904223u;
            return seed >> 8;
        };
        p.setPen(Qt::NoPen);
        const quint32 w = static_cast<quint32>(std::max(1, width()));
        const quint32 h = static_cast<quint32>(std::max(1, height()));
        for (int i = 0; i < 240; ++i) {
            const double x = static_cast<double>(next() % w);
            const double y = static_cast<double>(next() % h);
            const double r = 0.35 + (next() % 100) / 100.0 * 1.05;
            const int alpha = 70 + static_cast<int>(next() % 150);
            p.setBrush(QColor(215, 230, 255, alpha));
            p.drawEllipse(QPointF(x, y), r, r);
        }
        // 四颗带十字光晕的亮星。
        const QPointF bright[] = {
            QPointF(width() * 0.87, height() * 0.15),
            QPointF(width() * 0.73, height() * 0.76),
            QPointF(width() * 0.12, height() * 0.87),
            QPointF(width() * 0.31, height() * 0.10),
        };
        for (const QPointF& star : bright) {
            QRadialGradient halo(star, 7.0);
            halo.setColorAt(0.0, QColor(235, 244, 255, 150));
            halo.setColorAt(1.0, QColor(180, 210, 255, 0));
            p.setBrush(halo);
            p.drawEllipse(star, 7.0, 7.0);
            p.setBrush(QColor(250, 253, 255, 235));
            p.drawEllipse(star, 1.35, 1.35);
            p.setPen(QPen(QColor(210, 230, 255, 95), 0.8));
            p.drawLine(QPointF(star.x() - 4.6, star.y()), QPointF(star.x() + 4.6, star.y()));
            p.drawLine(QPointF(star.x(), star.y() - 4.6), QPointF(star.x(), star.y() + 4.6));
            p.setPen(Qt::NoPen);
        }
        // 内嵌细框，把窗口收成一张「星图卡」。
        p.setBrush(Qt::NoBrush);
        p.setPen(QPen(QColor(168, 190, 226, 70), 1.0));
        p.drawRect(QRectF(rect()).adjusted(9.5, 9.5, -9.5, -9.5));
    }
};

}  // namespace

MainWindow::MainWindow(const std::string& ephemerisPath, const std::string& dataPath,
                       QWidget* parent)
    : QMainWindow(parent), ephemerisPath_(ephemerisPath), dataPath_(dataPath) {
    setWindowTitle("instar 印星 · 吠陀占星工作台");
    // 北方盘改成 1.5 : 1 的横向矩形后，左栏需要更多宽度才能保住原来的盘面高度，
    // 窗口默认按屏幕可用区域放宽（上限 1700 × 940），小屏则铺满可用区域。
    QSize windowSize(1700, 940);
    if (const QScreen* screen = QGuiApplication::primaryScreen()) {
        const QSize available = screen->availableGeometry().size();
        windowSize.setWidth(std::min(windowSize.width(), available.width()));
        windowSize.setHeight(std::min(windowSize.height(), available.height()));
    }
    resize(windowSize);

    if (!dataPath_.empty()) {
        jyotish::PlaceDatabase::instance().load(dataPath_ + "/cities.csv");
    }

    // 启动默认：此刻 · 北京。想回到固定示例盘可用「文件 → 载入示例盘」。
    const QDateTime nowLocal = QDateTime::currentDateTime();
    const QDate today = nowLocal.date();
    const QTime nowClock = nowLocal.time();
    placeLabel_ = "北京 · 中国（北京市）";
    timezoneId_ = "Asia/Shanghai";
    birthData_.year = today.year();
    birthData_.month = today.month();
    birthData_.day = today.day();
    birthData_.hour = nowClock.hour();
    birthData_.minute = nowClock.minute();
    birthData_.second = nowClock.second();
    birthData_.latitude = 39.9042;
    birthData_.longitude = 116.4074;
    birthData_.timezoneHours = 8.0;
    birthData_.place = "北京";
    birthData_.ayanamsa = jyotish::Ayanamsa::Lahiri;
    transitRefDate_ = QDate::currentDate();
    transitRefTime_ = QTime::currentTime();

    buildMenus();
    buildToolBar();

    auto* central = new QWidget(this);
    setCentralWidget(central);

    auto* mainLayout = new QVBoxLayout(central);

    // 顶部只读资料条：日期时间 · 地点 · 度分秒经纬度 · 时区 · 岁差。
    auto* infoRow = new QHBoxLayout();
    infoLabel_ = new QLabel(this);
    infoLabel_->setObjectName("infoBar");
    infoLabel_->setTextFormat(Qt::RichText);
    infoLabel_->setWordWrap(true);
    infoLabel_->setTextInteractionFlags(Qt::TextSelectableByMouse);
    infoRow->addWidget(infoLabel_, 1);
    auto* editBirthButton = new QPushButton("编辑出生资料…", this);
    editBirthButton->setShortcut(QKeySequence("Ctrl+B"));
    infoRow->addWidget(editBirthButton, 0);
    mainLayout->addLayout(infoRow);

    planetTable_ = new QTableWidget(0, 7, this);
    planetTable_->setHorizontalHeaderLabels({"行星", "星座", "度数", "星宿", "Pada", "逆行", "速度"});
    planetTable_->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    planetTable_->horizontalHeader()->setSectionResizeMode(3, QHeaderView::ResizeToContents);
    for (int column = 1; column < 7; ++column) {
        if (column == 3) continue;
        planetTable_->horizontalHeader()->setSectionResizeMode(column, QHeaderView::Stretch);
    }
    planetTable_->verticalHeader()->setVisible(false);

    shadbalaTable_ = new QTableWidget(0, 10, this);
    shadbalaTable_->setHorizontalHeaderLabels({
        "行星", "位置力", "方位力", "时间力", "运动力", "自然力",
        "相位力", "总分", "要求", "比率"
    });
    shadbalaTable_->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    for (int column = 1; column < 10; ++column) {
        shadbalaTable_->horizontalHeader()->setSectionResizeMode(column, QHeaderView::Stretch);
    }
    shadbalaTable_->verticalHeader()->setVisible(false);

    // 八强页：可切换参考点的 Prastara 点阵 + BAV 合计 + SAV 概览。
    avPage_ = new QWidget(this);
    auto* avLayout = new QVBoxLayout(avPage_);
    auto* avTopRow = new QHBoxLayout();
    avTopRow->addWidget(new QLabel("参考点", avPage_));
    avReferenceCombo_ = new QComboBox(avPage_);
    for (int r = 0; r < jyotish::kAshtakaSize; ++r) {
        avReferenceCombo_->addItem(
            QString::fromStdString(jyotish::AshtakavargaCalculator::sourceName(r)), r);
    }
    avTopRow->addWidget(avReferenceCombo_, 1);
    avTopRow->addStretch(1);
    avLayout->addLayout(avTopRow);

    avNote_ = new QLabel(avPage_);
    avNote_->setWordWrap(true);
    avLayout->addWidget(avNote_);

    avTable_ = new QTableWidget(11, 14, avPage_);
    avTable_->verticalHeader()->setVisible(false);
    avTable_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    avTable_->setSelectionMode(QAbstractItemView::NoSelection);
    avTable_->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    avTable_->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    avTable_->horizontalHeader()->setSectionResizeMode(13, QHeaderView::ResizeToContents);
    avLayout->addWidget(avTable_, 1);

    // 运势页：参考日期 + 当前大运/中运摘要 + 大运主星点数表 + 行运九曜判定表。
    transitPage_ = new QWidget(this);
    auto* transitLayout = new QVBoxLayout(transitPage_);

    auto* transitTopRow = new QHBoxLayout();
    transitTopRow->addWidget(new QLabel("参考日期", transitPage_));
    transitDateEdit_ = new QDateEdit(QDate::currentDate(), transitPage_);
    transitDateEdit_->setCalendarPopup(true);
    transitDateEdit_->setDisplayFormat("yyyy-MM-dd");
    // QDateEdit 默认下限是 1752 年，不显式设定会在键入年份时被截断。
    transitDateEdit_->setDateRange(QDate(1200, 1, 1), QDate(2999, 12, 31));
    transitTopRow->addWidget(transitDateEdit_);
    auto* transitRefreshButton = new QPushButton("重新计算", transitPage_);
    transitTopRow->addWidget(transitRefreshButton);
    transitTopRow->addStretch(1);
    transitLayout->addLayout(transitTopRow);

    transitSummary_ = new QLabel(transitPage_);
    transitSummary_->setWordWrap(true);
    transitSummary_->setTextFormat(Qt::RichText);
    transitLayout->addWidget(transitSummary_);

    transitLayout->addWidget(new QLabel("大运主星落宫点数（自当前大运起 9 个）", transitPage_));
    dashaTable_ = new QTableWidget(0, 9, transitPage_);
    dashaTable_->setHorizontalHeaderLabels(
        {"主星", "起", "止", "星座", "宫位", "自身BAV", "宫SAV", "评分", "强弱"});
    dashaTable_->verticalHeader()->setVisible(false);
    dashaTable_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    dashaTable_->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    transitLayout->addWidget(dashaTable_, 1);

    transitLayout->addWidget(
        new QLabel("行运吉凶（吉宫自本命月亮起算；Vedha 妨碍与 Kakshya 细分）", transitPage_));
    transitTable_ = new QTableWidget(0, 11, transitPage_);
    transitTable_->setHorizontalHeaderLabels({"行星", "星座", "月宫", "升宫", "吉宫", "Vedha",
                                             "BAV", "SAV", "Kakshya", "评分", "判定"});
    transitTable_->verticalHeader()->setVisible(false);
    transitTable_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    transitTable_->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    transitLayout->addWidget(transitTable_, 1);

    // 大运页：三层 Vimshottari 时间轴 + 可展开的大运/中运/小运明细。
    dashaPage_ = new QWidget(this);
    auto* dashaLayout = new QVBoxLayout(dashaPage_);

    dashaSummary_ = new QLabel(dashaPage_);
    dashaSummary_->setWordWrap(true);
    dashaSummary_->setTextFormat(Qt::RichText);
    dashaLayout->addWidget(dashaSummary_);

    dashaTimelineWidget_ = new DashaTimelineWidget(dashaPage_);
    dashaLayout->addWidget(dashaTimelineWidget_);

    dashaLayout->addWidget(new QLabel("明细：大运 → 中运 → 小运", dashaPage_));
    dashaTree_ = new QTreeWidget(dashaPage_);
    dashaTree_->setColumnCount(5);
    dashaTree_->setHeaderLabels({"周期", "主星", "起", "止", "年数"});
    dashaTree_->header()->setSectionResizeMode(QHeaderView::ResizeToContents);
    dashaTree_->setUniformRowHeights(true);
    dashaLayout->addWidget(dashaTree_, 1);

    // 星历页：菜单分成「星历五支 / 当前星历 / 星历查询」三页。
    ephemerisPage_ = new QWidget(this);
    auto* epheOuter = new QVBoxLayout(ephemerisPage_);
    epheTabs_ = new QTabWidget(ephemerisPage_);
    epheTabs_->setObjectName("epheTabs");
    epheOuter->addWidget(epheTabs_);

    // ① 星历五支
    auto* panchangaPage = new QWidget(epheTabs_);
    auto* epheLayout = new QVBoxLayout(panchangaPage);
    panchangaNote_ = new QLabel(panchangaPage);
    panchangaNote_->setWordWrap(true);
    panchangaNote_->setTextFormat(Qt::RichText);
    epheLayout->addWidget(panchangaNote_);

    panchangaTable_ = new QTableWidget(5, 5, panchangaPage);
    panchangaTable_->setHorizontalHeaderLabels({"支", "值", "主星", "已过", "说明"});
    panchangaTable_->verticalHeader()->setVisible(false);
    panchangaTable_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    panchangaTable_->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    panchangaTable_->horizontalHeader()->setSectionResizeMode(4, QHeaderView::Stretch);
    panchangaTable_->setMaximumHeight(190);
    epheLayout->addWidget(panchangaTable_);
    epheLayout->addStretch(1);
    epheTabs_->addTab(panchangaPage, "星历五支");

    // ② 当前星历：今日九曜位置
    auto* currentEphePage = new QWidget(epheTabs_);
    auto* currentEpheLayout = new QVBoxLayout(currentEphePage);
    currentEpheLayout->addWidget(new QLabel("今日九曜恒星黄经（度分秒）", currentEphePage));
    currentEpheTable_ = new QTableWidget(0, 6, currentEphePage);
    currentEpheTable_->setHorizontalHeaderLabels(
        {"行星", "星座", "度数", "星宿", "逆行", "速度"});
    currentEpheTable_->verticalHeader()->setVisible(false);
    currentEpheTable_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    currentEpheTable_->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    currentEpheLayout->addWidget(currentEpheTable_, 1);
    epheTabs_->addTab(currentEphePage, "当前星历");

    // ③ 星历查询：起始日期 + 连续天数 + 逐日行星黄经
    auto* queryPage = new QWidget(epheTabs_);
    auto* queryLayout = new QVBoxLayout(queryPage);
    queryLayout->addWidget(new QLabel("行星逐日黄经（恒星制，度分秒）", queryPage));
    auto* epheTopRow = new QHBoxLayout();
    epheTopRow->addWidget(new QLabel("起始日期", queryPage));
    // 年/月/日分三个输入框：范围直接写死，键入任何年份都不会被下限截断。
    epheYearSpin_ = new QSpinBox(queryPage);
    epheYearSpin_->setObjectName("epheYear");
    epheYearSpin_->setRange(1200, 2999);
    epheYearSpin_->setSuffix(" 年");
    epheYearSpin_->setMinimumWidth(96);
    epheYearSpin_->setAccelerated(true);
    epheYearSpin_->setKeyboardTracking(false);  // 敲完回车/失焦才生效，避免中间值乱跳
    epheYearSpin_->setToolTip("可用键盘直接输入年份（1200–2999），也可用上下箭头逐步调整");
    epheMonthSpin_ = new QSpinBox(queryPage);
    epheMonthSpin_->setObjectName("epheMonth");
    epheMonthSpin_->setRange(1, 12);
    epheMonthSpin_->setSuffix(" 月");
    epheMonthSpin_->setKeyboardTracking(false);
    epheDaySpin_ = new QSpinBox(queryPage);
    epheDaySpin_->setObjectName("epheDay");
    epheDaySpin_->setRange(1, 31);
    epheDaySpin_->setSuffix(" 日");
    epheDaySpin_->setKeyboardTracking(false);
    epheTopRow->addWidget(epheYearSpin_);
    epheTopRow->addWidget(epheMonthSpin_);
    epheTopRow->addWidget(epheDaySpin_);
    auto* epheBirthButton = new QPushButton("出生日", queryPage);
    epheBirthButton->setObjectName("epheBirthDate");
    epheBirthButton->setToolTip("把起始日期设回出生日");
    epheTopRow->addWidget(epheBirthButton);
    auto* epheTodayButton = new QPushButton("今天", queryPage);
    epheTodayButton->setObjectName("epheToday");
    epheTopRow->addWidget(epheTodayButton);
    epheTopRow->addWidget(new QLabel("连续天数", queryPage));
    epheDaysSpin_ = new QSpinBox(queryPage);
    epheDaysSpin_->setObjectName("epheDays");
    epheDaysSpin_->setRange(1, 90);
    epheDaysSpin_->setValue(30);  // 默认连续 30 天，正好是一个月的逐日星历
    epheTopRow->addWidget(epheDaysSpin_);
    epheTopRow->addStretch(1);
    queryLayout->addLayout(epheTopRow);
    // 默认打开就是「今天的星历」：起始日期取系统当天（「出生日」按钮随时可切回去）。
    setEpheStartDate(QDate::currentDate());

    ephemerisTable_ = new QTableWidget(0, 10, queryPage);
    ephemerisTable_->setObjectName("ephemerisTable");
    ephemerisTable_->setHorizontalHeaderLabels({"日期", "太阳", "月亮", "水星", "金星", "火星",
                                                "木星", "土星", "罗睺", "计都"});
    ephemerisTable_->verticalHeader()->setVisible(false);
    ephemerisTable_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    ephemerisTable_->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    ephemerisTable_->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Fixed);
    ephemerisTable_->setColumnWidth(0, 92);
    QFont epheFont = ephemerisTable_->font();
    epheFont.setPointSizeF(8.5);
    ephemerisTable_->setFont(epheFont);
    ephemerisTable_->horizontalHeader()->setFont(epheFont);
    queryLayout->addWidget(ephemerisTable_, 1);
    epheTabs_->addTab(queryPage, "星历查询");

    // YOGA 页：当前盘的主要 Parashari 瑜伽。
    yogaPage_ = new QWidget(this);
    auto* yogaLayout = new QVBoxLayout(yogaPage_);
    yogaTable_ = new QTableWidget(0, 4, yogaPage_);
    yogaTable_->setHorizontalHeaderLabels({"瑜伽", "梵文名", "构成", "说明"});
    yogaTable_->verticalHeader()->setVisible(false);
    yogaTable_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    yogaTable_->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    yogaTable_->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Stretch);
    yogaLayout->addWidget(yogaTable_, 1);

    // Jaimini 页：Charakaraka + 星座相位 + Karaka 瑜伽。
    jaiminiPage_ = new QWidget(this);
    auto* jaiminiLayout = new QVBoxLayout(jaiminiPage_);
    jaiminiTable_ = new QTableWidget(0, 4, jaiminiPage_);
    jaiminiTable_->setHorizontalHeaderLabels({"类别", "名称", "内容", "说明"});
    jaiminiTable_->verticalHeader()->setVisible(false);
    jaiminiTable_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    jaiminiTable_->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    jaiminiTable_->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Stretch);
    jaiminiLayout->addWidget(jaiminiTable_, 1);

    // 合盘页：本命盘与第二张盘的月亮/上升/行星关系。
    synastryPage_ = new QWidget(this);
    auto* synastryLayout = new QVBoxLayout(synastryPage_);
    auto* synastryTop = new QHBoxLayout();
    auto* loadSecondButton = new QPushButton("载入第二张盘…", synastryPage_);
    auto* enterSecondButton = new QPushButton("新建第二张盘…", synastryPage_);
    synastryTop->addWidget(loadSecondButton);
    synastryTop->addWidget(enterSecondButton);
    synastryTop->addStretch(1);
    synastryLayout->addLayout(synastryTop);
    synastryNote_ = new QLabel(synastryPage_);
    synastryNote_->setWordWrap(true);
    synastryLayout->addWidget(synastryNote_);
    synastryTable_ = new QTableWidget(0, 5, synastryPage_);
    synastryTable_->setHorizontalHeaderLabels(
        {"行星", "第一盘", "第二盘", "宫位关系", "说明"});
    synastryTable_->verticalHeader()->setVisible(false);
    synastryTable_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    synastryTable_->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    synastryLayout->addWidget(synastryTable_, 1);

    // 流年页：右侧只放大运与流年两张表，版式对齐 Shri Jyoti Star 的 Gochara 窗口。
    //   大运表：五级链（大运 / 中运 / 小运 / 微运 / 瞬运）各自的起止日期；
    //   流年表：九曜在该时刻的精确落点与相对本命上升的宫位。
    annualPage_ = new QWidget(this);
    auto* annualLayout = new QVBoxLayout(annualPage_);
    annualLayout->setContentsMargins(6, 4, 6, 4);
    annualLayout->setSpacing(4);

    auto* dashaTitle = new QLabel(I18n::tr("大运（五级）"), annualPage_);
    QFont sectionFont = dashaTitle->font();
    sectionFont.setBold(true);
    dashaTitle->setFont(sectionFont);
    annualLayout->addWidget(dashaTitle);

    annualRefLabel_ = new QLabel(annualPage_);
    annualRefLabel_->setObjectName("annualRefLabel");
    annualLayout->addWidget(annualRefLabel_);

    annualDashaTable_ = new QTableWidget(0, 4, annualPage_);
    annualDashaTable_->setObjectName("annualDashaTable");
    annualDashaTable_->setHorizontalHeaderLabels({"层级", "主星", "起", "止"});
    annualDashaTable_->verticalHeader()->setVisible(false);
    annualDashaTable_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    annualDashaTable_->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    annualDashaTable_->setMinimumHeight(150);
    annualLayout->addWidget(annualDashaTable_, 0);

    // 行运（Gochara）明细：与圆心时刻同一取样，列出九曜当前落点。
    auto* gocharaLabel = new QLabel(I18n::tr("流年（Gochara）"), annualPage_);
    gocharaLabel->setObjectName("gocharaLabel");
    gocharaLabel->setFont(sectionFont);
    annualLayout->addWidget(gocharaLabel);

    annualTransitTable_ = new QTableWidget(0, 6, annualPage_);
    annualTransitTable_->setObjectName("annualTransitTable");
    annualTransitTable_->setHorizontalHeaderLabels(
        {"行星", "度数", "星座", "星宿", "本命宫", "状态"});
    annualTransitTable_->verticalHeader()->setVisible(false);
    annualTransitTable_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    annualTransitTable_->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    annualTransitTable_->setMinimumHeight(240);
    QFont gocharaFont = annualTransitTable_->font();
    gocharaFont.setPointSizeF(8.5);
    annualTransitTable_->setFont(gocharaFont);
    annualTransitTable_->horizontalHeader()->setFont(gocharaFont);
    annualLayout->addWidget(annualTransitTable_, 1);

    // 左侧竖条：十年 / 年 / 月 / 日 / 小时 / 分钟六个跨度，点一下就把参考时刻推进一格，
    // 圆盘与右侧大运、流年表随之重算；◀ ▶ 按当前跨度前后移动，「当前」回到此刻。
    transitBar_ = new QWidget(this);
    transitBar_->setObjectName("transitBar");
    transitBar_->setMinimumWidth(96);
    transitBar_->setMaximumWidth(104);
    auto* barLayout = new QVBoxLayout(transitBar_);
    barLayout->setContentsMargins(6, 8, 6, 8);
    barLayout->setSpacing(5);
    auto* barTitle = new QLabel(I18n::tr("流年"), transitBar_);
    barTitle->setAlignment(Qt::AlignCenter);
    barTitle->setFont(sectionFont);
    barLayout->addWidget(barTitle);
    barLayout->addSpacing(4);

    auto* stepGroup = new QButtonGroup(this);
    stepGroup->setExclusive(true);
    const QString stepNames[6] = {"十年", "年", "月", "日", "小时", "分钟"};
    for (int i = 0; i < 6; ++i) {
        auto* button = new QPushButton(I18n::tr(stepNames[i]), transitBar_);
        button->setCheckable(true);
        button->setObjectName(QString("transitStep%1").arg(i));
        button->setCursor(Qt::PointingHandCursor);
        button->setToolTip(I18n::tr("点一下按该跨度推进参考时刻"));
        stepGroup->addButton(button, i);
        barLayout->addWidget(button);
        if (i == 1) button->setChecked(true);  // 默认按「年」推进
    }
    connect(stepGroup, &QButtonGroup::idClicked, this, [this](int id) {
        stopTransitAutoRun();
        transitStep_ = id;
        stepTransitDate(1);
    });

    barLayout->addSpacing(8);
    auto* barDate = new QLabel(transitBar_);
    barDate->setObjectName("transitBarDate");
    barDate->setAlignment(Qt::AlignCenter);
    barDate->setWordWrap(true);
    transitBarDate_ = barDate;
    barLayout->addWidget(barDate);

    auto* arrows = new QHBoxLayout();
    auto* prevButton = new QPushButton(I18n::tr("上一格"), transitBar_);
    auto* nextButton = new QPushButton(I18n::tr("下一格"), transitBar_);
    prevButton->setText("◀");
    nextButton->setText("▶");
    for (QPushButton* button : {prevButton, nextButton}) {
        button->setMinimumWidth(34);
        button->setFixedHeight(26);
    }
    prevButton->setObjectName("transitPrevButton");
    nextButton->setObjectName("transitNextButton");
    prevButton->setToolTip(I18n::tr("按所选跨度后退一格"));
    nextButton->setToolTip(I18n::tr("按所选跨度前进一格；连点三下自动运行"));
    transitPrevButton_ = prevButton;
    transitNextButton_ = nextButton;
    arrows->addWidget(prevButton);
    arrows->addWidget(nextButton);
    barLayout->addLayout(arrows);

    // 自动运行提示：只在连点三下之后出现。
    transitAutoLabel_ = new QLabel(transitBar_);
    transitAutoLabel_->setObjectName("transitAutoLabel");
    transitAutoLabel_->setAlignment(Qt::AlignCenter);
    QFont autoFont = transitAutoLabel_->font();
    autoFont.setPointSizeF(8.0);
    transitAutoLabel_->setFont(autoFont);
    transitAutoLabel_->setVisible(false);
    barLayout->addWidget(transitAutoLabel_);

    connect(prevButton, &QPushButton::clicked, this, [this] {
        stopTransitAutoRun();  // 往回走就停自动
        stepTransitDate(-1);
    });
    connect(nextButton, &QPushButton::clicked, this, [this] {
        if (transitAuto_) {  // 自动运行中点一下 = 暂停
            stopTransitAutoRun();
            return;
        }
        // 连击判定：两次点击间隔不超过 0.7 秒才算「连击」，重头计数。
        const qint64 now = QDateTime::currentMSecsSinceEpoch();
        nextStreak_ = (nextStreak_ > 0 && now - lastNextClickMs_ <= 700) ? nextStreak_ + 1 : 1;
        lastNextClickMs_ = now;
        stepTransitDate(1);
        if (nextStreak_ >= 3) {
            nextStreak_ = 0;
            startTransitAutoRun();
        }
    });

    // 自动步进：间隔跟当前跨度挂钩（见 transitAutoIntervalMs），跨度越细跳得越快；
    // 测试可用 JYOTISH_TRANSIT_AUTO_MS 统一调快。
    transitAutoTimer_ = new QTimer(this);
    transitAutoTimer_->setInterval(transitAutoIntervalMs());
    connect(transitAutoTimer_, &QTimer::timeout, this, [this] {
        if (!transitAuto_ || !dataTabs_ || dataTabs_->currentWidget() != annualPage_) return;
        stepTransitDate(1);
    });

    // 「当前」= 实时跟随此刻：勾选后秒级心跳刷新圆心时刻、行运行星与两张表；
    // 再点一下（或改用跨度 / 箭头）即固定在当时的时刻。
    auto* nowButton = new QPushButton(I18n::tr("当前"), transitBar_);
    nowButton->setCheckable(true);
    nowButton->setObjectName("transitNowButton");
    nowButton->setCursor(Qt::PointingHandCursor);
    nowButton->setToolTip(I18n::tr("勾选后实时跟随此刻，时间与行运每秒刷新"));
    transitNowButton_ = nowButton;
    barLayout->addWidget(nowButton);
    connect(nowButton, &QPushButton::toggled, this, [this](bool live) {
        transitLive_ = live;
        if (live) {
            stopTransitAutoRun();
            transitRefDate_ = QDate::currentDate();
            transitRefTime_ = QTime::currentTime();
            updateTransitOverlay();
            if (transitLiveTimer_ &&
                (!dataTabs_ || dataTabs_->currentWidget() == annualPage_)) {
                transitLiveTimer_->start();
            }
        } else if (transitLiveTimer_) {
            transitLiveTimer_->stop();
        }
    });

    // 秒级心跳：只在流年页且实时开启时重算，避免其它页面无谓刷新。
    transitLiveTimer_ = new QTimer(this);
    transitLiveTimer_->setInterval(1000);
    connect(transitLiveTimer_, &QTimer::timeout, this, [this] {
        if (!transitLive_ || !dataTabs_ || dataTabs_->currentWidget() != annualPage_) return;
        transitRefDate_ = QDate::currentDate();
        transitRefTime_ = QTime::currentTime();
        updateTransitOverlay();
    });
    barLayout->addStretch(1);
    transitBar_->setVisible(false);

    dataTabs_ = new QTabWidget(this);
    dataTabs_->setObjectName("dataTabs");
    dataTabs_->addTab(planetTable_, "行星");
    dataTabs_->addTab(ephemerisPage_, "星历");
    dataTabs_->addTab(shadbalaTable_, "六强");
    dataTabs_->addTab(avPage_, "八强");
    dataTabs_->addTab(dashaPage_, "大运");
    dataTabs_->addTab(transitPage_, "运势");
    dataTabs_->addTab(annualPage_, "流年");
    dataTabs_->addTab(yogaPage_, "YOGA");
    dataTabs_->addTab(jaiminiPage_, "Jaimini");
    dataTabs_->addTab(synastryPage_, "合盘");
    dataTabs_->setMinimumWidth(460);

    chartWidget_ = new ChartWidget(this);

    // 星盘在左、资料页在右：盘面是主视图，表格负责细节。
    splitter_ = new QSplitter(this);
    splitter_->addWidget(chartWidget_);
    splitter_->addWidget(dataTabs_);
    splitter_->setStretchFactor(0, 1);
    splitter_->setStretchFactor(1, 2);
    splitter_->setSizes({1155, 505});
    splitter_->setChildrenCollapsible(false);

    // 流年页：左竖条（跨度选择）＋ 圆形流年盘 ＋ 右侧大运/流年表。
    auto* contentRow = new QHBoxLayout();
    contentRow->setContentsMargins(0, 0, 0, 0);
    contentRow->setSpacing(6);
    contentRow->addWidget(transitBar_, 0);
    contentRow->addWidget(splitter_, 1);
    mainLayout->addLayout(contentRow, 1);

    // 星历页独占数据区：隐藏左盘后由 QSplitter 自动把空间全部让给星历。
    // 流年页：左侧竖条出现，左盘加载行运外圈并保持接近正方形的宽度。
    // 通过页签信号统一处理，覆盖菜单入口和直接点击页签两种路径。
    connect(dataTabs_, &QTabWidget::currentChanged, this, [this](int) {
        QWidget* page = dataTabs_->currentWidget();
        if (chartWidget_) {
            chartWidget_->setVisible(page != ephemerisPage_);
        }
        const bool isAnnual = (page == annualPage_);
        if (transitBar_) transitBar_->setVisible(isAnnual);
        // 流年页是「看盘」视图：右侧页签只留「流年」一项，其余隐起；
        // 从菜单切到别的页时由 focusDataPage() 先全部恢复，再切页。
        if (dataTabs_->count() > 0) {
            const int annualIndex = dataTabs_->indexOf(annualPage_);
            for (int i = 0; i < dataTabs_->count(); ++i) {
                dataTabs_->setTabVisible(i, isAnnual ? (i == annualIndex) : true);
            }
        }
        if (chartWidget_ && !isAnnual) chartWidget_->clearTransitOverlay();
        applySplitterSizes();
        if (isAnnual) updateTransitOverlay();
        // 实时跟随只在流年页跑；切走暂停，切回来接着走。
        if (transitLiveTimer_) {
            if (isAnnual && transitLive_) {
                transitLiveTimer_->start();
            } else {
                transitLiveTimer_->stop();
            }
        }
        if (!isAnnual) stopTransitAutoRun();
    });

    // 点行星 → 状态栏说明它的相位覆盖面，盘面同步着色。
    connect(chartWidget_, &ChartWidget::planetPicked, this,
            [this](jyotish::Planet planet, bool selected) {
                if (!selected) {
                    statusBar()->showMessage(vargaInfoText());
                    return;
                }
                const std::vector<int> houses = chartWidget_->highlightedHouses();
                QStringList list;
                for (int house : houses) list << QString::number(house);
                QString nature;
                switch (ChartWidget::natureOf(planet)) {
                    case ChartWidget::Nature::Benefic: nature = "吉星 → 绿色"; break;
                    case ChartWidget::Nature::Malefic: nature = "凶星 → 红色"; break;
                    case ChartWidget::Nature::Neutral: nature = "中性 → 黄色"; break;
                }
                statusBar()->showMessage(
                    QString("%1（%2）相位第 %3 宫 · %4 · 再点一次或点空白处取消")
                        .arg(planetChineseName(planet),
                             QString::fromStdString(jyotish::planetName(planet)))
                        .arg(list.join("、"), nature));
            });

    // 点宫位数字 → 状态栏说明该宫宫主星落宫强弱，盘面上宫主星缓慢闪烁。
    connect(chartWidget_, &ChartWidget::housePicked, this, [this](int house, bool selected) {
        if (!selected) {
            statusBar()->showMessage(vargaInfoText());
            return;
        }
        const jyotish::Planet lord = chartWidget_->houseLord(house);
        const int ascSign =
            static_cast<int>(std::floor(natalChart_.ascendantSidereal / 30.0)) % 12;
        const int sign = ((ascSign + house - 1) % 12 + 12) % 12;
        QString dignity;
        switch (chartWidget_->lordDignity(house)) {
            case ChartWidget::Nature::Benefic: dignity = "庙旺 → 绿色闪烁"; break;
            case ChartWidget::Nature::Malefic: dignity = "入弱 → 红色闪烁"; break;
            case ChartWidget::Nature::Neutral: dignity = "中性 → 黄色闪烁"; break;
        }
        if (lord == jyotish::Planet::Ascendant) {
            statusBar()->showMessage(
                QString("第 %1 宫（%2）· 该宫无主星 · 再点一次或点空白处取消")
                    .arg(house).arg(signNameCn(sign)));
            return;
        }
        int lordSign = -1;
        for (const auto& position : natalChart_.planets) {
            if (position.planet != lord) continue;
            lordSign = position.sign;
            break;
        }
        statusBar()->showMessage(
            QString("第 %1 宫（%2）宫主星 %3 · 落 %4 · %5 · 再点一次或点空白处取消")
                .arg(house)
                .arg(signNameCn(sign))
                .arg(planetChineseName(lord))
                .arg(lordSign >= 0 ? signNameCn(lordSign) : QString("—"))
                .arg(dignity));
    });

    connect(editBirthButton, &QPushButton::clicked, this, &MainWindow::openBirthDialog);
    connect(avReferenceCombo_, &QComboBox::currentIndexChanged, this,
            [this](int) { updateAshtakavarga(); });
    connect(transitRefreshButton, &QPushButton::clicked, this, &MainWindow::updateTransit);
    auto onEpheDateEdited = [this] {
        // 用户自己挑了日期，就别再自动跟回出生日。
        epheFollowBirth_ = false;
        updateEphemeris();
    };
    for (QSpinBox* spin : {epheYearSpin_, epheMonthSpin_}) {
        connect(spin, &QSpinBox::valueChanged, this, [this, onEpheDateEdited](int) {
            syncEpheDayRange();
            onEpheDateEdited();
        });
    }
    connect(epheDaySpin_, &QSpinBox::valueChanged, this, [onEpheDateEdited](int) {
        onEpheDateEdited();
    });
    connect(epheBirthButton, &QPushButton::clicked, this, [this] {
        epheFollowBirth_ = true;
        setEpheStartDate(QDate(birthData_.year, birthData_.month, birthData_.day));
        updateEphemeris();
    });
    connect(epheTodayButton, &QPushButton::clicked, this, [this] {
        epheFollowBirth_ = false;
        setEpheStartDate(QDate::currentDate());
        updateEphemeris();
    });
    connect(epheDaysSpin_, &QSpinBox::valueChanged, this, [this](int) { updateEphemeris(); });
    connect(transitDateEdit_, &QDateEdit::dateChanged, this, [this](const QDate&) {
        updateTransit();
        updateDashaTimeline();
    });
    connect(dashaTimelineWidget_, &DashaTimelineWidget::mahadashaSelected, this, [this](int index) {
        if (!dashaTree_ || index < 0 || index >= dashaTree_->topLevelItemCount()) return;
        auto* item = dashaTree_->topLevelItem(index);
        dashaTree_->setCurrentItem(item);
        dashaTree_->scrollToItem(item);
    });
    connect(loadSecondButton, &QPushButton::clicked, this, &MainWindow::openSecondChart);
    connect(enterSecondButton, &QPushButton::clicked, this, &MainWindow::enterSecondChart);
    connect(chartWidget_, &ChartWidget::blankContextMenu, this,
            &MainWindow::showChartContextMenu);
    connect(chartWidget_, &ChartWidget::planetContextMenu, this,
            &MainWindow::showPlanetContextMenu);

    calculateChart();
    Theme::apply(this);
    I18n::apply(this);
}

// 菜单栏下面的一行图标工具栏。动作对象与菜单共用，所以快捷键、勾选状态、
// 文案翻译都只有一份；这里只负责图标与排布。
void MainWindow::buildToolBar() {
    toolBar_ = addToolBar(I18n::tr("主工具栏"));
    toolBar_->setObjectName("mainToolBar");
    toolBar_->setMovable(false);
    toolBar_->setFloatable(false);
    toolBar_->setIconSize(QSize(22, 22));
    toolBar_->setToolButtonStyle(Qt::ToolButtonIconOnly);

    const qreal dpr = devicePixelRatioF();
    // nullptr 表示分隔线。
    const struct ToolItem {
        QAction* action;
        const char* icon;
    } items[] = {
        {newAction_, "new"},
        {openAction_, "open"},
        {saveAction_, "save"},
        {nullptr, nullptr},
        {natalAction_, "natal"},
        {annualAction_, "annual"},
        {synastryAction_, "synastry"},
        {nullptr, nullptr},
        {ephemerisAction_, "ephemeris"},
        {printAction_, "print"},
    };
    for (const ToolItem& item : items) {
        if (item.action == nullptr) {
            toolBar_->addSeparator();
            continue;
        }
        item.action->setIcon(toolIcon(QString::fromLatin1(item.icon), dpr));
        toolBar_->addAction(item.action);
    }
    // 只显图标时，按钮提示就用动作名（换语言时会跟着菜单一起翻译）。
    toolBar_->setToolTip(I18n::tr(QStringLiteral("工具栏")));
}

void MainWindow::buildMenus() {
    // ── 文件 ──────────────────────────────────────────────────────────
    auto* fileMenu = menuBar()->addMenu("文件(&F)");
    newAction_ = fileMenu->addAction("新建…", this, &MainWindow::openBirthDialog);
    newAction_->setShortcut(QKeySequence("Ctrl+N"));
    fileMenu->addSeparator();
    openAction_ = fileMenu->addAction("打开…", this, &MainWindow::openChart);
    openAction_->setShortcut(QKeySequence::Open);
    saveAction_ = fileMenu->addAction("保存", this, [this] { saveChart(); });
    saveAction_->setShortcut(QKeySequence("Ctrl+S"));
    auto* saveAsAction = fileMenu->addAction("另存为…", this, [this] { saveChartAs(); });
    saveAsAction->setShortcut(QKeySequence("Ctrl+Shift+S"));
    fileMenu->addSeparator();
    auto* importAction = fileMenu->addAction("导入星盘…", this, &MainWindow::importChart);
    importAction->setShortcut(QKeySequence("Ctrl+Shift+O"));
    fileMenu->addAction("导出为 JHD（Jagannatha Hora / Parashara's Light）…", this,
                        [this] { exportJhd(); });
    fileMenu->addSeparator();
    printAction_ = fileMenu->addAction("打印星盘…", this, &MainWindow::printChart);
    printAction_->setShortcut(QKeySequence::Print);
    fileMenu->addSeparator();
    fileMenu->addAction("载入示例盘（1990-01-01 北京）", this, [this] {
        birthData_.year = 1990;
        birthData_.month = 1;
        birthData_.day = 1;
        birthData_.hour = 12;
        birthData_.minute = 0;
        birthData_.latitude = 39.9042;
        birthData_.longitude = 116.4074;
        birthData_.timezoneHours = 8.0;
        birthData_.place = "北京";
        placeLabel_ = "北京 · 中国（北京市）";
        timezoneId_ = "Asia/Shanghai";
        calculateChart();
    });
    fileMenu->addSeparator();

    // 设置 → 语言（英文 / 中文 / 梵文）
    auto* settingsMenu = fileMenu->addMenu("设置");
    auto* languageMenu = settingsMenu->addMenu("语言");
    languageGroup_ = new QActionGroup(this);
    languageGroup_->setExclusive(true);
    const I18n::Language languages[] = {I18n::Language::Chinese, I18n::Language::English,
                                        I18n::Language::Sanskrit};
    for (I18n::Language language : languages) {
        const QString name = I18n::languageName(language);
        auto* action = languageMenu->addAction(name);
        action->setCheckable(true);
        action->setChecked(language == I18n::language());
        action->setData(static_cast<int>(language));
        languageGroup_->addAction(action);
        connect(action, &QAction::triggered, this, [this, language] {
            applyCurrentLanguage(language);
        });
    }
    fileMenu->addSeparator();
    auto* quitAction = fileMenu->addAction("退出", this, &QWidget::close);
    quitAction->setShortcut(QKeySequence("Ctrl+Q"));

    // ── 出生资料 / 视图（保留原有入口） ──────────────────────────────
    auto* birthMenu = menuBar()->addMenu("出生资料(&B)");
    auto* editAction = birthMenu->addAction("编辑出生资料…", this, &MainWindow::openBirthDialog);
    editAction->setShortcut(QKeySequence("Ctrl+B"));

    auto* ayanamsaMenu = birthMenu->addMenu("岁差（Ayanamsa）");
    ayanamsaGroup_ = new QActionGroup(this);
    ayanamsaGroup_->setExclusive(true);
    for (const auto& info : jyotish::ayanamsaList()) {
        auto* action = ayanamsaMenu->addAction(QString::fromUtf8(info.chinese));
        action->setCheckable(true);
        action->setChecked(info.id == birthData_.ayanamsa);
        action->setData(static_cast<int>(info.id));
        action->setToolTip(QString::fromUtf8(info.name));
        ayanamsaGroup_->addAction(action);
        const int id = static_cast<int>(info.id);
        connect(action, &QAction::triggered, this, [this, id] { setAyanamsa(id); });
    }
    birthMenu->addSeparator();
    auto* referenceAction =
        birthMenu->addAction("行运参考日期…", this, [this] { promptReferenceDate(); });
    referenceAction->setShortcut(QKeySequence("Ctrl+R"));

    auto* viewMenu = menuBar()->addMenu("视图(&V)");
    natalAction_ = viewMenu->addAction("本命盘", this, [this] { showNatalTab(); });
    natalAction_->setShortcut(QKeySequence("Ctrl+1"));
    viewMenu->addSeparator();
    auto* pagesMenu = viewMenu->addMenu("数据页");
    pagesMenu->addAction("行星", this, [this] { focusDataPage(planetTable_); });
    ephemerisAction_ = pagesMenu->addAction("星历查询", this, [this] { showEphemerisTab(); });
    ephemerisAction_->setShortcut(QKeySequence("Ctrl+E"));
    pagesMenu->addAction("六强", this, [this] { showShadbalaTab(); });
    pagesMenu->addAction("八强", this, [this] { showAshtakavargaTab(); });
    pagesMenu->addAction("大运", this, [this] { showDashaTab(); });
    pagesMenu->addAction("运势", this, [this] { showTransitTab(); });
    annualAction_ = pagesMenu->addAction("流年", this, [this] { showAnnualTab(); });
    pagesMenu->addAction("YOGA", this, [this] { showYogaTab(); });
    pagesMenu->addAction("Jaimini", this, [this] { showJaiminiTab(); });
    synastryAction_ = pagesMenu->addAction("合盘", this, [this] { showSynastryTab(); });

    auto* vargaMenu = viewMenu->addMenu("分盘（Varga）");
    vargaGroup_ = new QActionGroup(this);
    vargaGroup_->setExclusive(true);
    for (const auto& info : jyotish::VargaCalculator::supportedDivisions()) {
        auto* action = vargaMenu->addAction(
            QString("D%1  %2").arg(info.division).arg(QString::fromStdString(info.sanskritName)));
        action->setCheckable(true);
        action->setChecked(info.division == currentVarga_);
        action->setData(info.division);
        vargaGroup_->addAction(action);
        const int division = info.division;
        connect(action, &QAction::triggered, this, [this, division] { setVarga(division); });
    }

    // ── 星历 ──────────────────────────────────────────────────────────
    auto* ephemerisMenu = menuBar()->addMenu("星历");
    ephemerisMenu->addAction("星历五支", this, [this] {
        showEphemerisTab();
        epheTabs_->setCurrentIndex(0);
    });
    ephemerisMenu->addAction("当前星历", this, [this] {
        showEphemerisTab();
        epheTabs_->setCurrentIndex(1);
        updateCurrentEphemeris();
    });
    ephemerisMenu->addAction("星历查询", this, [this] {
        showEphemerisTab();
        epheTabs_->setCurrentIndex(2);
    });

    // ── 流运 ──────────────────────────────────────────────────────────
    auto* transitMenu = menuBar()->addMenu("流运(&T)");
    transitMenu->addAction("流年", this, &MainWindow::showAnnualTab);
    transitMenu->addAction("大运", this, &MainWindow::showDashaTab);

    // ── YOGA：把当前盘的主要瑜伽直接列进菜单 ─────────────────────────
    yogaMenu_ = menuBar()->addMenu("YOGA(&Y)");
    yogaMenu_->addAction("查看全部 YOGA", this, &MainWindow::showYogaTab);
    yogaMenu_->addSeparator();
    refreshYogaMenu();

    // ── 合盘 ──────────────────────────────────────────────────────────
    auto* synastryMenu = menuBar()->addMenu("合盘(&S)");
    synastryMenu->addAction("载入第二张盘…", this, &MainWindow::openSecondChart);
    synastryMenu->addAction("新建第二张盘…", this, &MainWindow::enterSecondChart);
    synastryMenu->addSeparator();
    synastryMenu->addAction("查看合盘结果", this, &MainWindow::showSynastryTab);

    // ── Jaimini ───────────────────────────────────────────────────────
    auto* jaiminiMenu = menuBar()->addMenu("Jaimini(&J)");
    jaiminiMenu->addAction("主要 Jaimini 参数", this, &MainWindow::showJaiminiTab);
    jaiminiMenu->addAction("Charakaraka（自性 karaka）", this, &MainWindow::showJaiminiTab);
    jaiminiMenu->addAction("Jaimini 相位", this, &MainWindow::showJaiminiTab);
    jaiminiMenu->addAction("Jaimini 瑜伽", this, &MainWindow::showJaiminiTab);

    // ── 帮助 ──────────────────────────────────────────────────────────
    auto* helpMenu = menuBar()->addMenu("帮助(&H)");
    helpMenu->addAction("推荐书籍…", this, [this] { showBookList(); });
    helpMenu->addSeparator();
    helpMenu->addAction("软件使用", this, [this] {
        QMessageBox::information(
            this, I18n::tr("软件使用"),
            I18n::tr("1. 文件 → 新建，输入出生日期、时间与地点；也可打开 .jys / .jhd 星盘。\n"
                     "2. 星盘点行星看相位，点星座数字看宫主星强弱；悬浮数字显示该宫星座。\n"
                     "3. 在盘面空白处右键：南方排盘 / 北方排盘 / 分区 / YOGA / 设置。\n"
                     "4. 星历、流运、YOGA、合盘、Jaimini 菜单可查看相应分析页。\n"
                     "5. 文件 → 设置 → 语言可切换英文、中文、梵文。"));
    });
    helpMenu->addAction("关于", this, [this] {
        QMessageBox::about(
            this, I18n::tr("关于 instar 印星"),
            QString("<b>instar · 印星</b> v0.7<br><br>"
                    "%1<br><br>"
                    "%2<br>%3<br>%4<br>%5")
                .arg(I18n::tr("一学因学习印占使用Workbuddy制作于2026年12月12日，版本：0.7"))
                .arg(I18n::tr("星历：Swiss Ephemeris（%1）")
                         .arg(highPrecisionEphemeris_ ? "Swiss .se1" : "Moshier 内置"))
                .arg(I18n::tr("岁差：%1").arg(
                    QString::fromUtf8(jyotish::ayanamsaName(birthData_.ayanamsa))))
                .arg(I18n::tr("地名库：%1 个城市")
                         .arg(jyotish::PlaceDatabase::instance().size()))
                .arg(I18n::tr("对软件有什么建议可通过Email联系：546031617@qq.com")));
    });
}

void MainWindow::openBirthDialog() {
    BirthDataDialog dialog(birthData_, placeLabel_, timezoneId_, this);
    if (dialog.exec() != QDialog::Accepted) return;
    birthData_ = dialog.result();
    placeLabel_ = dialog.placeLabel();
    timezoneId_ = dialog.timezoneId();
    syncAyanamsaMenu();
    calculateChart();
}

bool MainWindow::setPlaceByName(const QString& name) {
    const jyotish::PlaceDatabase& database = jyotish::PlaceDatabase::instance();
    jyotish::PlaceEntry const* entry = database.exact(name.toStdString());
    // 命令行参数在中文系统上是 GBK，而地名库是 UTF-8：一次转码再试，兼容 Git Bash。
    if (entry == nullptr) {
        const QString repaired = QString::fromUtf8(name.toLocal8Bit());
        if (repaired != name) entry = database.exact(repaired.toStdString());
    }
    if (entry == nullptr) {
        auto results = database.search(name.toStdString(), 1);
        if (results.empty()) {
            const QString repaired = QString::fromUtf8(name.toLocal8Bit());
            if (repaired != name) results = database.search(repaired.toStdString(), 1);
        }
        if (results.empty()) return false;
        entry = results.front();
    }

    birthData_.latitude = entry->latitude;
    birthData_.longitude = entry->longitude;
    birthData_.place = entry->city;
    placeLabel_ = QString::fromStdString(entry->displayName());
    timezoneId_ = QString::fromStdString(entry->timezone);

    const QTimeZone zone(timezoneId_.toUtf8());
    if (zone.isValid()) {
        const QDateTime local(QDate(birthData_.year, birthData_.month, birthData_.day),
                              QTime(birthData_.hour, birthData_.minute,
                                    static_cast<int>(birthData_.second)),
                              zone);
        birthData_.timezoneHours = local.offsetFromUtc() / 3600.0;
        birthData_.daylightSaving = false;
    }
    calculateChart();
    return true;
}

void MainWindow::setAyanamsaByName(const QString& key) {
    jyotish::Ayanamsa ayanamsa = jyotish::Ayanamsa::Lahiri;
    if (!jyotish::ayanamsaFromKey(key.toStdString(), ayanamsa)) return;
    birthData_.ayanamsa = ayanamsa;
    syncAyanamsaMenu();
    calculateChart();
}

void MainWindow::setAyanamsa(int ayanamsaId) {    const auto ayanamsa = static_cast<jyotish::Ayanamsa>(ayanamsaId);
    if (birthData_.ayanamsa == ayanamsa) return;
    birthData_.ayanamsa = ayanamsa;
    calculateChart();
}

void MainWindow::syncAyanamsaMenu() {
    if (!ayanamsaGroup_) return;
    for (QAction* action : ayanamsaGroup_->actions()) {
        action->setChecked(action->data().toInt() == static_cast<int>(birthData_.ayanamsa));
    }
}

void MainWindow::setVarga(int division) {
    if (division == currentVarga_) return;
    currentVarga_ = division;
    if (vargaGroup_) {
        for (QAction* action : vargaGroup_->actions()) {
            action->setChecked(action->data().toInt() == division);
        }
    }
    updateVarga();
}

void MainWindow::promptReferenceDate() {
    QDialog dialog(this);
    dialog.setWindowTitle("行运参考日期");
    auto* layout = new QVBoxLayout(&dialog);
    layout->addWidget(new QLabel("大运与行运按该日期计算：", &dialog));
    auto* edit = new QDateEdit(transitDateEdit_ ? transitDateEdit_->date() : QDate::currentDate(),
                               &dialog);
    edit->setCalendarPopup(true);
    edit->setDisplayFormat("yyyy-MM-dd");
    edit->setDateRange(QDate(1200, 1, 1), QDate(2999, 12, 31));
    layout->addWidget(edit);
    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
    layout->addWidget(buttons);
    connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    if (dialog.exec() == QDialog::Accepted) setReferenceDate(edit->date());
}

QString MainWindow::vargaInfoText() const {
    if (!chartReady_) return QString();
    try {
        const jyotish::VargaChart varga =
            jyotish::VargaCalculator::compute(natalChart_, currentVarga_);
        QString topic;
        for (const auto& info : jyotish::VargaCalculator::supportedDivisions()) {
            if (info.division == currentVarga_) {
                topic = QString::fromStdString(info.topic);
                break;
            }
        }
        return I18n::tr(QString("D%1 %2　分盘上升：%3　主题：%4"))
            .arg(currentVarga_)
            .arg(QString::fromStdString(jyotish::VargaCalculator::divisionName(currentVarga_)))
            .arg(signNameCn(varga.ascendantSign))
            .arg(I18n::tr(topic));
    } catch (const std::exception&) {
        return QString();
    }
}

void MainWindow::updateInfoBar() {
    if (!infoLabel_) return;
    const QString dateText = QString("%1-%2-%3 %4:%5:%6")
                                 .arg(birthData_.year)
                                 .arg(birthData_.month, 2, 10, QChar('0'))
                                 .arg(birthData_.day, 2, 10, QChar('0'))
                                 .arg(birthData_.hour, 2, 10, QChar('0'))
                                 .arg(birthData_.minute, 2, 10, QChar('0'))
                                 .arg(static_cast<int>(birthData_.second), 2, 10, QChar('0'));
    const QString coordinates =
        QString("%1　%2")
            .arg(QString::fromStdString(
                jyotish::formatDms(birthData_.latitude, true)))
            .arg(QString::fromStdString(
                jyotish::formatDms(birthData_.longitude, false)));
    const int offsetMinutes = static_cast<int>(std::lround(birthData_.timezoneHours * 60.0));
    const QString offsetText = QString("UTC%1%2:%3")
                                   .arg(offsetMinutes < 0 ? "-" : "+")
                                   .arg(std::abs(offsetMinutes) / 60, 2, 10, QChar('0'))
                                   .arg(std::abs(offsetMinutes) % 60, 2, 10, QChar('0'));
    const QString ayanamsaText =
        chartReady_ ? QString("%1 %2")
                          .arg(ayanamsaNameForLang(birthData_.ayanamsa))
                          .arg(QString::fromStdString(
                              jyotish::formatDmsAngle(natalChart_.ayanamsa)))
                    : ayanamsaNameForLang(birthData_.ayanamsa);

    QString tag;
    if (grahaLagnaActive_) {
        tag = I18n::tr("　【以 %1 为上升】")
                  .arg(QString::fromStdString(jyotish::planetName(grahaLagnaPlanet_)));
    }
    infoLabel_->setText(
        I18n::tr(QString("<b>%1</b>　%2　%3 %4　岁差 %5%6"))
            .arg(dateText,
                 placeLabel_.isEmpty() ? I18n::tr("（未指定地名）") : I18n::placeLabel(placeLabel_),
                 coordinates, offsetText, ayanamsaText, tag));
}

void MainWindow::showShadbalaTab() {
    if (dataTabs_) focusDataPage(shadbalaTable_);
}

void MainWindow::showAshtakavargaTab() {
    if (dataTabs_ && avPage_) focusDataPage(avPage_);
}

void MainWindow::showTransitTab() {
    if (dataTabs_ && transitPage_) focusDataPage(transitPage_);
}

void MainWindow::showEphemerisTab() {
    if (!dataTabs_ || !ephemerisPage_) return;
    focusDataPage(ephemerisPage_);
    // 已处于星历页时页签信号不会再次触发，这里仍保证星盘被隐藏。
    if (chartWidget_) chartWidget_->hide();
}

void MainWindow::showBookList() {
    BookListDialog dialog(this);
    dialog.exec();
}

void MainWindow::showDashaTab() {
    if (dataTabs_ && dashaPage_) focusDataPage(dashaPage_);
}

void MainWindow::setReferenceDate(const QDate& date) {
    if (!date.isValid()) return;
    transitRefDate_ = date;
    // 命令行只给日期：钟点清空，取样沿用出生钟点，并退出实时跟随。
    transitRefTime_ = QTime();
    transitLive_ = false;
    if (transitLiveTimer_) transitLiveTimer_->stop();
    stopTransitAutoRun();
    if (transitNowButton_ && transitNowButton_->isChecked()) {
        const QSignalBlocker blocker(transitNowButton_);
        transitNowButton_->setChecked(false);
    }
    if (transitDateEdit_) {
        QSignalBlocker blocker(transitDateEdit_);
        transitDateEdit_->setDate(date);
    }
    updateTransit();
    if (dataTabs_ && annualPage_ && dataTabs_->currentWidget() == annualPage_) {
        updateTransitOverlay();
    }
}

void MainWindow::setInitialVarga(int division) {
    for (const auto& info : jyotish::VargaCalculator::supportedDivisions()) {
        if (info.division != division) continue;
        currentVarga_ = division;
        if (vargaGroup_) {
            for (QAction* action : vargaGroup_->actions()) {
                action->setChecked(action->data().toInt() == division);
            }
        }
        updateVarga();
        return;
    }
}

void MainWindow::calculateChart() {
    try {
        jyotish::VedicCalculator calculator(ephemerisPath_, birthData_.ayanamsa);
        const jyotish::NatalChart chart = calculator.computeNatalChart(birthData_);
        natalChart_ = chart;
        // 每次按出生资料重算都回到本命盘：保存原始盘，清除「以行星为上升」派生状态。
        natalChartOriginal_ = chart;
        grahaLagnaActive_ = false;
        chartReady_ = true;
        highPrecisionEphemeris_ = calculator.usingHighPrecisionEphemeris();

        refreshChartViews();
    } catch (const std::exception& error) {
        QMessageBox::critical(this, "计算失败", error.what());
    }
}

void MainWindow::refreshChartViews() {
    try {
        const jyotish::NatalChart& chart = natalChart_;
        planetTable_->setRowCount(static_cast<int>(chart.planets.size()));
        for (int row = 0; row < static_cast<int>(chart.planets.size()); ++row) {
            const auto& position = chart.planets[row];
            planetTable_->setItem(row, 0, new QTableWidgetItem(QString::fromStdString(jyotish::planetName(position.planet))));
            planetTable_->setItem(row, 1, new QTableWidgetItem(QString::number(position.sign + 1)));
            planetTable_->setItem(row, 2, new QTableWidgetItem(QString::number(position.degreesInSign, 'f', 4)));

            const int nakshatra = jyotish::Nakshatra::indexOf(position.siderealLongitude);
            const jyotish::NakshatraInfo& nakInfo = jyotish::Nakshatra::info(nakshatra);
            auto* nakItem = new QTableWidgetItem(
                QString("%1 %2").arg(nakshatra + 1).arg(QString::fromUtf8(nakInfo.sanskrit)));
            nakItem->setToolTip(QString::fromStdString(jyotish::Nakshatra::label(nakshatra)));
            planetTable_->setItem(row, 3, nakItem);
            planetTable_->setItem(
                row, 4,
                new QTableWidgetItem(QString::number(
                    jyotish::Nakshatra::padaOf(position.siderealLongitude))));
            planetTable_->setItem(row, 5,
                                  new QTableWidgetItem(position.retrograde ? I18n::tr("是")
                                                                           : I18n::tr("否")));
            planetTable_->setItem(row, 6, new QTableWidgetItem(QString::number(position.speed, 'f', 4)));
        }

        avReport_ = jyotish::AshtakavargaCalculator::compute(natalChart_);
        avReady_ = true;
        // 南印度盘外缘的「宫位名 + SAV 分数」标注。
        if (chartWidget_) chartWidget_->setSavScores(avReport_.sarvaByHouse);
        updateInfoBar();
        updateVarga();
        updateShadbala();
        updateAshtakavarga();
        updateTransit();
        updateDashaTimeline();
        // 换盘时星历页默认保持当前选择；只有停在「出生日」模式下才改为跟随新盘出生日。
        updateEphemeris();
        updateCurrentEphemeris();
        updateYoga();
        updateJaimini();
        updateSynastry();
        updateAnnual();
        if (dataTabs_ && dataTabs_->currentWidget() == annualPage_) updateTransitOverlay();
    } catch (const std::exception& error) {
        QMessageBox::critical(this, "计算失败", error.what());
    }
}

void MainWindow::updateShadbala() {
    if (!chartReady_) return;

    const jyotish::ShadbalaReport report =
        jyotish::ShadbalaCalculator::compute(natalChart_, birthData_);
    shadbalaTable_->setRowCount(static_cast<int>(report.planets.size()));
    for (int row = 0; row < static_cast<int>(report.planets.size()); ++row) {
        const auto& entry = report.planets[row];
        const auto& c = entry.components;
        const QStringList values = {
            QString::fromStdString(jyotish::planetName(entry.planet)),
            QString::number(c.sthana(), 'f', 1),
            QString::number(c.dig(), 'f', 1),
            QString::number(c.kala(), 'f', 1),
            QString::number(c.cheshta(), 'f', 1),
            QString::number(c.naisargika(), 'f', 1),
            QString::number(c.drik(), 'f', 1),
            QString::number(c.totalRupas(), 'f', 2),
            QString::number(entry.requiredRupas, 'f', 1),
            QString::number(entry.ratio(), 'f', 2)
        };
        for (int column = 0; column < values.size(); ++column) {
            shadbalaTable_->setItem(row, column, new QTableWidgetItem(values[column]));
        }
    }
}

void MainWindow::updateAshtakavarga() {
    if (!avReady_ || !avTable_ || !avNote_) return;

    const int reference = avReferenceCombo_->currentData().toInt();
    const auto& av = avReport_;

    QStringList headers;
    headers << I18n::tr("项目");
    for (int h = 0; h < 12; ++h) headers << I18n::tr("%1宫").arg(h + 1);
    headers << I18n::tr("合计");
    avTable_->setHorizontalHeaderLabels(headers);

    auto put = [this](int row, int col, const QString& text) {
        auto* item = new QTableWidgetItem(text);
        item->setTextAlignment(Qt::AlignCenter);
        avTable_->setItem(row, col, item);
        return item;
    };
    auto bold = [](QTableWidgetItem* item) {
        QFont font = item->font();
        font.setBold(true);
        item->setFont(font);
    };

    // 8 位贡献者的 Prastara 点阵（按从上升起算的宫位）。
    for (int c = 0; c < jyotish::kAshtakaSize; ++c) {
        put(c, 0, ashtakaSourceName(c));
        int total = 0;
        for (int h = 0; h < 12; ++h) {
            const int sign = (av.ascendantSign + h) % 12;
            const int mark = av.prastara[reference][c][sign];
            if (mark) ++total;
            auto* item = put(c, h + 1, mark ? "●" : "");
            if (mark) item->setBackground(QColor(255, 241, 198));
        }
        put(c, 13, QString::number(total));
    }

    // 该参考点的 Bhinnashtakavarga 合计（单格 0–8）。
    put(8, 0, I18n::tr("BAV 合计"));
    for (int h = 0; h < 12; ++h) {
        const int value = av.bhinnaByHouse[reference][h];
        auto* item = put(8, h + 1, QString::number(value));
        if (value >= 5) item->setBackground(QColor(255, 218, 150));
        else if (value <= 2) item->setBackground(QColor(224, 232, 242));
        bold(item);
    }
    auto* bavTotalItem = put(8, 13, QString::number(av.bavTotals[reference]));
    bold(bavTotalItem);

    // Sarvashtakavarga（七张行星表之和，Lagna 表不计入）。
    put(9, 0, I18n::tr("SAV 七表"));
    for (int h = 0; h < 12; ++h) {
        const int value = av.sarvaByHouse[h];
        auto* item = put(9, h + 1, QString::number(value));
        if (value >= 30) item->setBackground(QColor(255, 205, 140));
        else if (value < 25) item->setBackground(QColor(220, 228, 240));
        bold(item);
    }
    auto* savTotalItem = put(9, 13, QString::number(av.sarvaTotal));
    bold(savTotalItem);

    put(10, 0, I18n::tr("吉凶"));
    for (int h = 0; h < 12; ++h) {
        const std::string label =
            jyotish::AshtakavargaCalculator::strengthLabel(av.sarvaByHouse[h]);
        put(10, h + 1, label == "strong" ? I18n::tr("强")
                                        : (label == "medium" ? I18n::tr("中") : I18n::tr("弱")));
    }
    put(10, 13, I18n::tr("28 线"));

    QString sequence;
    for (int h = 0; h < 12; ++h) {
        const int sign = (av.ascendantSign + h) % 12;
        sequence += QString("%1:%2 ").arg(h + 1).arg(sign + 1);
    }
    avNote_->setText(
        I18n::tr("参考点：%1　BAV 合计 %2 分（固定值，%3）　列 = 从上升起算的宫位，"
                  "「宫:星座」= %4\n"
                  "● = 该贡献者在此宫投下 1 个吉点；BAV 单格 0–8。"
                  "SAV 为七张行星 BAV 之和（Lagna 表不计入），恒 337，基准线 28。"
                  "D1 星盘右上角的淡色小数字即该宫 SAV 分数。")
            .arg(ashtakaSourceName(reference))
            .arg(av.bavTotals[reference])
            .arg(reference == 7 ? I18n::tr("参考表") : I18n::tr("计入 SAV"))
            .arg(sequence));
}

void MainWindow::updateVarga() {
    if (!chartReady_) return;

    const int division = currentVarga_;
    try {
        const jyotish::VargaChart varga = jyotish::VargaCalculator::compute(natalChart_, division);
        chartWidget_->setChart(varga);
        chartWidget_->setAscendantLongitude(natalChart_.ascendantSidereal);
        statusBar()->showMessage(vargaInfoText());
    } catch (const std::exception& error) {
        QMessageBox::critical(this, "分盘计算失败", error.what());
    }
}

double MainWindow::referenceJulianDay() const {
    if (!transitDateEdit_) return natalChart_.julianDayUT;
    const QDate date = transitDateEdit_->date();
    jyotish::BirthData reference;
    reference.year = date.year();
    reference.month = date.month();
    reference.day = date.day();
    reference.hour = 12;
    reference.minute = 0;
    reference.timezoneHours = birthData_.timezoneHours;
    return jyotish::localToJulianDayUT(reference);
}

void MainWindow::updateTransit() {
    if (!chartReady_ || !transitDateEdit_ || !dashaTable_ || !transitTable_) return;

    const double referenceJd = referenceJulianDay();
    try {
        jyotish::VedicCalculator calculator(ephemerisPath_);
        const std::vector<jyotish::PlanetPosition> positions =
            calculator.computeTransitPositions(referenceJd);
        transitReport_ = jyotish::DashaTransitAnalyzer::analyze(natalChart_, positions, referenceJd);
        transitReady_ = true;
    } catch (const std::exception& error) {
        transitReady_ = false;
        QMessageBox::critical(this, "运势计算失败", error.what());
        return;
    }

    const auto& report = transitReport_;

    auto shortDate = [](int year, int month, int day) {
        return QString("%1-%2-%3")
            .arg(year)
            .arg(month, 2, 10, QChar('0'))
            .arg(day, 2, 10, QChar('0'));
    };
    auto periodText = [&shortDate](const jyotish::DashaPeriod& period) {
        return QString("%1 → %2")
            .arg(shortDate(period.startYear, period.startMonth, period.startDay))
            .arg(shortDate(period.endYear, period.endMonth, period.endDay));
    };
    auto planetText = [](jyotish::Planet planet) { return planetChineseName(planet); };
    auto strengthText = [](const std::string& label) {
        return I18n::tr(QString::fromStdString(label));
    };
    auto bavText = [](int bindus) {
        return bindus >= 0 ? QString("%1/8").arg(bindus) : I18n::tr("无表");
    };

    transitSummary_->setText(
        I18n::tr("<b>参考 %1</b>　大运 <b>%2</b> %3<br>"
                  "中运 <b>%4</b> %5<br>"
                  "综合 <b>%6 / %7</b>　行运均分 %8　"
                  "<span style='color:#666'>综合 = 0.40×大运 + 0.20×中运 + 0.40×行运</span>")
            .arg(shortDate(report.year, report.month, report.day))
            .arg(planetText(report.mahadasha.lord))
            .arg(periodText(report.mahadasha))
            .arg(planetText(report.antardasha.lord))
            .arg(periodText(report.antardasha))
            .arg(QString::number(report.score, 'f', 1))
            .arg(strengthText(report.verdict))
            .arg(QString::number(report.transitAverage, 'f', 1)));

    auto putCell = [](QTableWidget* table, int row, int column, const QString& text,
                      bool bold = false, const QColor& background = QColor()) {
        auto* item = new QTableWidgetItem(text);
        item->setTextAlignment(Qt::AlignCenter);
        if (bold) {
            QFont font = item->font();
            font.setBold(true);
            item->setFont(font);
        }
        if (background.isValid()) item->setBackground(background);
        table->setItem(row, column, item);
    };

    // 大运主星落宫点数：未来 9 个大运，当前大运高亮。
    const QColor currentDashaColor(255, 244, 214);
    dashaTable_->setRowCount(static_cast<int>(report.mahadashaTimeline.size()));
    for (int row = 0; row < static_cast<int>(report.mahadashaTimeline.size()); ++row) {
        const auto& outlook = report.mahadashaTimeline[row];
        const bool isCurrent = referenceJd >= outlook.period.startJulianDay &&
                               referenceJd < outlook.period.endJulianDay;
        const QColor background = isCurrent ? currentDashaColor : QColor();
        const QStringList values = {
            planetText(outlook.period.lord),
            shortDate(outlook.period.startYear, outlook.period.startMonth, outlook.period.startDay),
            shortDate(outlook.period.endYear, outlook.period.endMonth, outlook.period.endDay),
            QString::number(outlook.strength.sign + 1),
            QString::number(outlook.strength.house),
            bavText(outlook.strength.ownSignBindus),
            QString::number(outlook.strength.houseSav),
            QString::number(outlook.strength.score, 'f', 1),
            strengthText(outlook.strength.label)
        };
        for (int column = 0; column < values.size(); ++column) {
            putCell(dashaTable_, row, column, values[column], isCurrent, background);
        }
    }

    // 行运吉凶：吉宫、Vedha 妨碍、行运星座 BAV/SAV、Kakshya 与综合判定。
    const QColor goodColor(255, 235, 190);
    const QColor fairColor(245, 245, 245);
    const QColor badColor(220, 228, 240);
    transitTable_->setRowCount(static_cast<int>(report.transits.size()));
    for (int row = 0; row < static_cast<int>(report.transits.size()); ++row) {
        const auto& entry = report.transits[row];
        const QString vedha =
            entry.vedhaActive
                ? I18n::tr("%1·第%2宫").arg(planetText(entry.vedhaBy)).arg(entry.vedhaHouse)
                : QString("—");
        const QString kakshya =
            entry.kakshyaIndex >= 0
                ? QString("%1/%2%3")
                      .arg(entry.kakshyaIndex + 1)
                      .arg(ashtakaSourceName(entry.kakshyaLord))
                      .arg(entry.kakshyaFavorable ? " ✓" : " ✗")
                : QString("—");
        const QStringList values = {
            planetText(entry.planet),
            QString::number(entry.sign + 1),
            QString::number(entry.houseFromMoon),
            QString::number(entry.houseFromLagna),
            entry.gocharaFavorable ? "✓" : "—",
            vedha,
            entry.ownBavBindus >= 0 ? QString::number(entry.ownBavBindus) : QString("—"),
            QString::number(entry.signSav),
            kakshya,
            QString::number(entry.score, 'f', 1),
            I18n::tr(QString::fromStdString(entry.verdict))
        };

        QColor background = badColor;
        if (entry.score >= 65.0) background = goodColor;
        else if (entry.score >= 40.0) background = fairColor;

        for (int column = 0; column < values.size(); ++column) {
            putCell(transitTable_, row, column, values[column], column == 10, background);
        }
        if (entry.vedhaActive) {
            auto* item = transitTable_->item(row, 5);
            if (item) {
                item->setForeground(QColor(150, 60, 30));
                item->setToolTip(I18n::tr("自本命月亮第 %1 宫有%2 行运，按 Vedha 妨碍本宫吉运")
                                     .arg(entry.vedhaHouse)
                                     .arg(planetText(entry.vedhaBy)));
            }
        }
    }
}

void MainWindow::updateDashaTimeline() {
    if (!chartReady_ || !dashaTimelineWidget_ || !dashaTree_) return;

    double moonLongitude = -1.0;
    for (const auto& position : natalChart_.planets) {
        if (position.planet == jyotish::Planet::Moon) {
            moonLongitude = position.siderealLongitude;
            break;
        }
    }
    if (moonLongitude < 0.0) return;

    const double referenceJd = referenceJulianDay();
    dashaTimeline_ = jyotish::DashaTimeline::build(moonLongitude, natalChart_.julianDayUT,
                                                  referenceJd, jyotish::DashaTimeline::kMaxDepth);
    dashaReady_ = true;
    dashaTimelineWidget_->setReport(dashaTimeline_);

    auto dateText = [](double jd) {
        int year = 0, month = 0, day = 0;
        jyotish::julianDayToGregorian(jd, year, month, day);
        return QString("%1-%2-%3")
            .arg(year)
            .arg(month, 2, 10, QChar('0'))
            .arg(day, 2, 10, QChar('0'));
    };
    auto cnName = [](jyotish::Planet lord) { return planetChineseName(lord); };

    const auto& report = dashaTimeline_;
    const jyotish::NakshatraInfo& nakInfo = jyotish::Nakshatra::info(report.moonNakshatra);

    QString pathText;
    for (std::size_t i = 0; i < report.currentPath.size(); ++i) {
        const QString levelNames[3] = {I18n::tr("大运"), I18n::tr("中运"), I18n::tr("小运")};
        pathText += QString("%1%2 <b>%3</b>")
                        .arg(i == 0 ? "" : " → ")
                        .arg(levelNames[i])
                        .arg(cnName(report.currentPath[i].lord));
        pathText += I18n::tr("（%1 起）").arg(dateText(report.currentPath[i].startJulianDay));
    }

    dashaSummary_->setText(
        I18n::tr("月亮 <b>第%1宿 %2</b>（%3）第 <b>%4</b> pada　"
                 "出生大运 <b>%5</b>：已过 %6 年，余额 %7 年，真实起点 %8<br>"
                 "参考 %9 所处：%10")
            .arg(report.moonNakshatra + 1)
            .arg(QString::fromUtf8(nakInfo.sanskrit))
            // 中文用中文宿名放在括号里；英文/梵文的宿名与 %2 相同，留空避免重复。
            .arg(I18n::language() == I18n::Language::Chinese
                     ? nakshatraNameForLang(report.moonNakshatra)
                     : QString())
            .arg(report.moonPada)
            .arg(cnName(report.birthLord))
            .arg(report.elapsedYears, 0, 'f', 2)
            .arg(report.balanceYears, 0, 'f', 2)
            .arg(dateText(report.anchorJulianDay))
            .arg(dateText(referenceJd))
            .arg(pathText));

    // 明细树：大运 → 中运 → 小运，并把参考时刻所在节点设为当前项。
    dashaTree_->clear();
    const QString levelNames[3] = {I18n::tr("大运"), I18n::tr("中运"), I18n::tr("小运")};
    QTreeWidgetItem* currentMaha = nullptr;
    QTreeWidgetItem* currentAntar = nullptr;
    QTreeWidgetItem* currentPratyantar = nullptr;
    const QString hintText = I18n::tr("   [参考日所处]");

    for (const auto& maha : report.mahadashas) {
        auto* mahaItem = new QTreeWidgetItem(dashaTree_);
        mahaItem->setText(0, levelNames[0]);
        mahaItem->setText(1, cnName(maha.lord));
        mahaItem->setText(2, dateText(maha.startJulianDay));
        mahaItem->setText(3, dateText(maha.endJulianDay));
        mahaItem->setText(4, QString::number(maha.lengthDays() / jyotish::DashaTimeline::kJulianYear,
                                             'f', 2));
        const bool mahaCurrent = maha.contains(referenceJd);
        if (mahaCurrent) {
            currentMaha = mahaItem;
            mahaItem->setText(0, levelNames[0] + hintText);
        }
        for (const auto& antar : maha.children) {
            auto* antarItem = new QTreeWidgetItem(mahaItem);
            antarItem->setText(0, levelNames[1]);
            antarItem->setText(1, cnName(antar.lord));
            antarItem->setText(2, dateText(antar.startJulianDay));
            antarItem->setText(3, dateText(antar.endJulianDay));
            antarItem->setText(4, QString::number(
                                     antar.lengthDays() / jyotish::DashaTimeline::kJulianYear, 'f', 2));
            const bool antarCurrent = mahaCurrent && antar.contains(referenceJd);
            if (antarCurrent) {
                currentAntar = antarItem;
                antarItem->setText(0, levelNames[1] + hintText);
            }
            for (const auto& pratyantar : antar.children) {
                auto* item = new QTreeWidgetItem(antarItem);
                item->setText(0, levelNames[2]);
                item->setText(1, cnName(pratyantar.lord));
                item->setText(2, dateText(pratyantar.startJulianDay));
                item->setText(3, dateText(pratyantar.endJulianDay));
                item->setText(4, QString::number(pratyantar.lengthDays() /
                                                     jyotish::DashaTimeline::kJulianYear,
                                                 'f', 2));
                if (antarCurrent && pratyantar.contains(referenceJd)) {
                    currentPratyantar = item;
                    item->setText(0, levelNames[2] + hintText);
                }
            }
        }
    }

    for (int i = 0; i < dashaTree_->topLevelItemCount(); ++i) {
        dashaTree_->topLevelItem(i)->setExpanded(false);
    }
    if (currentMaha) {
        currentMaha->setExpanded(true);
        if (currentAntar) currentAntar->setExpanded(true);
    }
    QTreeWidgetItem* current = currentPratyantar ? currentPratyantar
                               : (currentAntar ? currentAntar : currentMaha);
    if (current) {
        dashaTree_->setCurrentItem(current);
        dashaTree_->scrollToItem(current);
    }
}

namespace {

QString signNameCn(int sign) {
    static const QStringList names = {"白羊", "金牛", "双子", "巨蟹", "狮子", "处女",
                                      "天秤", "天蝎", "射手", "摩羯", "水瓶", "双鱼"};
    if (sign < 0 || sign >= names.size()) return QString();
    return I18n::tr(names[sign]);
}

// 27°43'2.7" 这类角度文本（不带半球字母）。
QString angleText(double degrees) {
    return QString::fromStdString(jyotish::formatDmsAngle(degrees, 1));
}

QString percentText(double fraction) {
    return QString::number(fraction * 100.0, 'f', 1) + "%";
}

}  // namespace

QDate MainWindow::epheStartDate() const {
    const QDate fallback(birthData_.year, birthData_.month, birthData_.day);
    if (epheYearSpin_ == nullptr || epheMonthSpin_ == nullptr || epheDaySpin_ == nullptr) {
        return fallback;
    }
    const QDate date(epheYearSpin_->value(), epheMonthSpin_->value(), epheDaySpin_->value());
    return date.isValid() ? date : fallback;
}

void MainWindow::setEpheStartDate(const QDate& date) {
    if (!date.isValid() || epheYearSpin_ == nullptr) return;
    QSignalBlocker by(epheYearSpin_);
    QSignalBlocker bm(epheMonthSpin_);
    QSignalBlocker bd(epheDaySpin_);
    epheYearSpin_->setValue(date.year());
    epheMonthSpin_->setValue(date.month());
    epheDaySpin_->setMaximum(date.daysInMonth());  // 先放宽上限，31 → 30 这类切换才不会被截
    epheDaySpin_->setValue(date.day());
}

void MainWindow::syncEpheDayRange() {
    if (epheYearSpin_ == nullptr) return;
    const int days = QDate(epheYearSpin_->value(), epheMonthSpin_->value(), 1).daysInMonth();
    QSignalBlocker blocker(epheDaySpin_);
    epheDaySpin_->setMaximum(days);
    if (epheDaySpin_->value() > days) epheDaySpin_->setValue(days);
}

void MainWindow::updateEphemeris() {
    if (!chartReady_ || panchangaTable_ == nullptr) return;

    panchanga_ = jyotish::Panchanga::compute(natalChart_, birthData_.timezoneHours);

    auto setRow = [this](int row, const QString& limb, const QString& value, const QString& lord,
                         const QString& passed, const QString& note) {
        const QStringList cells = {limb, value, lord, passed, note};
        for (int column = 0; column < cells.size(); ++column) {
            auto* item = new QTableWidgetItem(cells[column]);
            if (column < 4) item->setTextAlignment(Qt::AlignCenter);
            panchangaTable_->setItem(row, column, item);
        }
    };

    const auto& tithi = panchanga_.tithi;
    const auto& vara = panchanga_.vara;
    const auto& nakshatra = panchanga_.nakshatra;
    const auto& yoga = panchanga_.yoga;
    const auto& karana = panchanga_.karana;

    setRow(0, I18n::tr("Tithi 月日"),
           I18n::tr("%1 %2（第 %3 支）").arg(QString::fromStdString(tithi.detail),
                                            QString::fromStdString(tithi.name),
                                            QString::number(tithi.number)),
           "-", percentText(tithi.fraction), I18n::tr("月亮超前太阳 ") + angleText(panchanga_.elongation));
    setRow(1, I18n::tr("Vara 曜日"), QString::fromStdString(vara.name),
           QString::fromStdString(jyotish::planetName(panchanga_.varaLord)), "-",
           I18n::tr("出生地本地曜日（第 %1 日）").arg(vara.number));
    setRow(2, I18n::tr("Nakshatra 月宿"),
           I18n::tr("%1（%2）").arg(QString::fromStdString(nakshatra.name),
                                   QString::fromStdString(nakshatra.detail)),
           QString::fromStdString(jyotish::planetName(panchanga_.nakshatraLord)),
           percentText(nakshatra.fraction),
           QString(I18n::tr("月亮恒星黄经 ") + angleText(panchanga_.moonSidereal)));
    setRow(3, I18n::tr("Yoga 瑜伽"), I18n::tr("%1（第 %2）").arg(QString::fromStdString(yoga.name),
                                                              QString::number(yoga.number)),
           "-", percentText(yoga.fraction),
           I18n::tr("日月黄经之和 ") + angleText(jyotish::normalizeDegrees(panchanga_.sunSidereal +
                                                                panchanga_.moonSidereal)));
    setRow(4, I18n::tr("Karana 半日支"), I18n::tr("%1（第 %2）").arg(QString::fromStdString(karana.name),
                                                                 QString::number(karana.number)),
           "-", percentText(karana.fraction),
           I18n::tr("朔望月共 60 个半日支，每 6° 一支"));

    panchangaNote_->setText(
        I18n::tr("<b>星历五支</b>　太阳 %1　月亮 %2　月亮超前 %3　·　"
                  "岁差 %4 %5　·　时区 UTC%6%7")
            .arg(angleText(panchanga_.sunSidereal), angleText(panchanga_.moonSidereal),
                 angleText(panchanga_.elongation),
                 ayanamsaNameForLang(birthData_.ayanamsa),
                 angleText(natalChart_.ayanamsa),
                 birthData_.timezoneHours < 0 ? "-" : "+",
                 QString::number(std::fabs(birthData_.timezoneHours), 'f', 2)));

    // 逐日行星星历
    if (ephemerisTable_ == nullptr || epheYearSpin_ == nullptr) return;
    if (epheFollowBirth_) {
        // 只有「跟随出生日」模式才对齐；用户自己挑过日期就不再覆盖。
        setEpheStartDate(QDate(birthData_.year, birthData_.month, birthData_.day));
    }

    jyotish::VedicCalculator calculator(ephemerisPath_, birthData_.ayanamsa);
    const int days = epheDaysSpin_ != nullptr ? epheDaysSpin_->value() : 15;
    const QDate start = epheStartDate();
    ephemerisTable_->setRowCount(days);

    for (int row = 0; row < days; ++row) {
        const QDate date = start.addDays(row);
        jyotish::BirthData sample = birthData_;
        sample.year = date.year();
        sample.month = date.month();
        sample.day = date.day();
        const double jd = jyotish::localToJulianDayUT(sample);
        const auto positions = calculator.computeTransitPositions(jd);

        auto* dateItem = new QTableWidgetItem(date.toString("yyyy-MM-dd"));
        dateItem->setTextAlignment(Qt::AlignCenter);
        ephemerisTable_->setItem(row, 0, dateItem);

        for (const auto& position : positions) {
            const int column = static_cast<int>(position.planet) + 1;
            if (column < 1 || column >= ephemerisTable_->columnCount()) continue;
            const int sign = jyotish::signIndex(position.siderealLongitude);
            const double degrees = jyotish::degreesWithinSign(position.siderealLongitude);
            const int degreePart = static_cast<int>(std::floor(degrees));
            const int minutePart =
                static_cast<int>(std::floor((degrees - degreePart) * 60.0));
            auto* item = new QTableWidgetItem(QString("%1 %2°%3'")
                                                  .arg(signNameCn(sign))
                                                  .arg(degreePart)
                                                  .arg(minutePart, 2, 10, QChar('0')));
            item->setTextAlignment(Qt::AlignCenter);
            item->setToolTip(QString("%1 %2%3")
                                 .arg(signNameCn(sign), angleText(degrees),
                                      position.retrograde ? I18n::tr("（逆行）") : ""));
            if (position.retrograde) item->setForeground(QColor("#b03030"));
            ephemerisTable_->setItem(row, column, item);
        }
    }
}

void MainWindow::applyRecord(const jyotish::ChartRecord& record, const QString& path) {
    birthData_ = record.data;
    placeLabel_ = QString::fromStdString(record.placeLabel);
    timezoneId_ = QString::fromStdString(record.timezoneId);
    chartName_ = QString::fromStdString(record.name);
    currentFilePath_ = path;
    syncAyanamsaMenu();
    calculateChart();
    statusBar()->showMessage(
        I18n::tr("已载入「%1」：%2-%3-%4 %5:%6")
            .arg(chartName_)
            .arg(birthData_.year, 4, 10, QChar('0'))
            .arg(birthData_.month, 2, 10, QChar('0'))
            .arg(birthData_.day, 2, 10, QChar('0'))
            .arg(birthData_.hour, 2, 10, QChar('0'))
            .arg(birthData_.minute, 2, 10, QChar('0')),
        8000);
}

void MainWindow::openChart() {
    const QString path = QFileDialog::getOpenFileName(
        this, I18n::tr("打开星盘"), currentFilePath_,
        "Jyotish Studio 存档 (*.jys);;星盘文件 (*.jys *.jhd *.xml);;所有文件 (*)");
    if (path.isEmpty()) return;

    jyotish::ChartRecord record;
    std::string error;
    if (!jyotish::ChartFile::load(path.toStdString(), record, error)) {
        QMessageBox::warning(this, "打开失败", QString::fromStdString(error));
        return;
    }
    applyRecord(record, path);
}

void MainWindow::importChart() {
    const QString path = QFileDialog::getOpenFileName(
        this, "导入星盘（Parashara's Light / Jagannatha Hora）", QString(),
        "星盘文件 (*.jhd *.xml *.jys);;JHD 星盘 (*.jhd);;Parashara's Light XML (*.xml);;"
        "Jyotish Studio 存档 (*.jys);;所有文件 (*)");
    if (path.isEmpty()) return;

    jyotish::ChartRecord record;
    std::string error;
    if (!jyotish::ChartFile::load(path.toStdString(), record, error)) {
        QMessageBox::warning(this, I18n::tr("导入失败"),
                             QString::fromStdString(error) +
                                 "\n\n支持：Jagannatha Hora / Parashara's Light 的 .jhd、"
                                 "Parashara's Light 7+ 的 .xml、本程序的 .jys。");
        return;
    }
    applyRecord(record, path);
}

bool MainWindow::saveChart() {
    if (currentFilePath_.isEmpty() ||
        !currentFilePath_.endsWith(".jys", Qt::CaseInsensitive)) {
        return saveChartAs();
    }
    jyotish::ChartRecord record;
    record.data = birthData_;
    record.name = chartName_.isEmpty() ? "本命盘" : chartName_.toStdString();
    record.placeLabel = placeLabel_.toStdString();
    record.timezoneId = timezoneId_.toStdString();
    record.data.place = birthData_.place;

    std::string error;
    if (!jyotish::ChartFile::save(currentFilePath_.toStdString(), record, error)) {
        QMessageBox::warning(this, I18n::tr("保存失败"), QString::fromStdString(error));
        return false;
    }
    statusBar()->showMessage(I18n::tr("已保存到 ") + currentFilePath_, 6000);
    return true;
}

bool MainWindow::saveChartAs() {
    QString suggested = chartName_.isEmpty() ? QString("本命盘") : chartName_;
    suggested += ".jys";
    const QString path = QFileDialog::getSaveFileName(
        this, I18n::tr("保存星盘"), suggested,
        "Jyotish Studio 存档 (*.jys);;所有文件 (*)");
    if (path.isEmpty()) return false;
    currentFilePath_ = path;
    if (chartName_.isEmpty()) chartName_ = QFileInfo(path).completeBaseName();
    return saveChart();
}

bool MainWindow::exportJhd() {
    jyotish::ChartRecord record;
    record.data = birthData_;
    record.name = chartName_.toStdString();
    record.country = birthData_.place;
    if (record.country.empty()) record.country = placeLabel_.toStdString();

    QString suggested = chartName_.isEmpty() ? QString("chart") : chartName_;
    suggested += ".jhd";
    const QString path = QFileDialog::getSaveFileName(
        this, "导出为 JHD（Jagannatha Hora / Parashara's Light）", suggested,
        "JHD 星盘 (*.jhd);;所有文件 (*)");
    if (path.isEmpty()) return false;

    std::string error;
    if (!jyotish::ChartFile::saveJhd(path.toStdString(), record, error)) {
        QMessageBox::warning(this, I18n::tr("导出失败"), QString::fromStdString(error));
        return false;
    }
    statusBar()->showMessage(I18n::tr("已导出 JHD：") + path + I18n::tr("（JHD 不保存岁差，读取方以自己的设置计算）"),
                             8000);
    return true;
}

void MainWindow::printChart() {
    if (!chartReady_) {
        QMessageBox::information(this, I18n::tr("打印星盘"), I18n::tr("还没有可打印的星盘，请先输入出生资料。"));
        return;
    }

    // 开发用：JYOTISH_PRINT_PNG=<路径> 时把整张打印版面直接渲染成 200dpi 图片，
    // 不用连打印机也能核对版面。
    const QString pngPath = qEnvironmentVariable("JYOTISH_PRINT_PNG");
    if (!pngPath.isEmpty()) {
        const int dpi = 200;
        QImage image(QSize(static_cast<int>(8.27 * dpi), static_cast<int>(11.69 * dpi)),
                     QImage::Format_ARGB32_Premultiplied);
        image.fill(Qt::white);
        QPainter painter(&image);
        painter.setRenderHint(QPainter::Antialiasing, true);
        painter.setRenderHint(QPainter::TextAntialiasing, true);
        paintChartSheet(painter, QRectF(0, 0, image.width(), image.height()), dpi);
        painter.end();
        image.save(pngPath);
        return;
    }

    QPrinter printer(QPrinter::HighResolution);
    printer.setPageSize(QPageSize(QPageSize::A4));
    printer.setPageOrientation(QPageLayout::Portrait);
    printer.setDocName(chartName_.isEmpty() ? QString("本命盘") : chartName_);

    // 开发用：JYOTISH_PRINT_PDF=<路径> 时直接输出 PDF，不弹打印对话框，
    // 便于无人值守检查版面（也方便用户先存成 PDF 再决定要不要打印）。
    const QString pdfPath = qEnvironmentVariable("JYOTISH_PRINT_PDF");
    if (!pdfPath.isEmpty()) {
        printer.setOutputFormat(QPrinter::PdfFormat);
        printer.setOutputFileName(pdfPath);
    } else {
        QPrintDialog dialog(&printer, this);
        dialog.setWindowTitle(I18n::tr("打印星盘"));
        if (dialog.exec() != QDialog::Accepted) return;
    }

    QPainter painter;
    if (!painter.begin(&printer)) {
        QMessageBox::warning(this, I18n::tr("打印失败"), I18n::tr("无法初始化打印机。"));
        return;
    }
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setRenderHint(QPainter::TextAntialiasing, true);

    const int dpi = printer.resolution();
    paintChartSheet(painter, printer.pageLayout().paintRectPixels(dpi), dpi);
    painter.end();
}

// 一页星盘纸：标题 + 出生资料 + 星盘图 + 行星位置表 + 页脚。
void MainWindow::paintChartSheet(QPainter& painter, const QRectF& page, int dpi) {
    const double pad = dpi * 0.26;
    const QRectF area = page.adjusted(pad, pad, -pad, -pad);
    const QColor ink(46, 38, 28);

    QFont titleFont = font();
    titleFont.setPointSizeF(15.0);
    titleFont.setBold(true);
    QFont metaFont = font();
    metaFont.setPointSizeF(9.0);
    QFont sectionFont = font();
    sectionFont.setPointSizeF(9.5);
    sectionFont.setBold(true);
    QFont cellFont = font();
    cellFont.setPointSizeF(8.0);
    QFont tinyFont = font();
    tinyFont.setPointSizeF(7.0);

    painter.setPen(ink);

    // 标题
    double y = area.top();
    const double titleHeight = dpi * 0.34;
    painter.setFont(titleFont);
    painter.drawText(QRectF(area.left(), y, area.width(), titleHeight),
                     Qt::AlignHCenter | Qt::AlignVCenter,
                     QString("%1　·　D%2 %3")
                         .arg(chartName_.isEmpty() ? QString("本命盘") : chartName_)
                         .arg(currentVarga_)
                         .arg(QString::fromStdString(
                             jyotish::VargaCalculator::divisionName(currentVarga_))));
    y += titleHeight;

    // 出生资料两行
    painter.setFont(metaFont);
    const double metaHeight = dpi * 0.17;
    const QString birthText =
        QString("%1-%2-%3　%4:%5　UTC%6　%7")
            .arg(birthData_.year, 4, 10, QChar('0'))
            .arg(birthData_.month, 2, 10, QChar('0'))
            .arg(birthData_.day, 2, 10, QChar('0'))
            .arg(birthData_.hour, 2, 10, QChar('0'))
            .arg(birthData_.minute, 2, 10, QChar('0'))
            .arg(birthData_.timezoneHours >= 0
                     ? QString("+%1").arg(birthData_.timezoneHours, 0, 'g', 4)
                     : QString::number(birthData_.timezoneHours, 'g', 4))
            .arg(placeLabel_);
    painter.drawText(QRectF(area.left(), y, area.width(), metaHeight),
                     Qt::AlignHCenter | Qt::AlignVCenter, birthText);
    y += metaHeight;

    const QString geoText =
        QString("%1　%2　" + I18n::tr("岁差") + " %3")
            .arg(QString::fromStdString(jyotish::formatDms(birthData_.latitude, true)))
            .arg(QString::fromStdString(jyotish::formatDms(birthData_.longitude, false)))
            .arg(ayanamsaNameForLang(birthData_.ayanamsa));
    painter.drawText(QRectF(area.left(), y, area.width(), metaHeight),
                     Qt::AlignHCenter | Qt::AlignVCenter, geoText);
    y += metaHeight + dpi * 0.08;

    // 行星位置表（两列，各 5 行）
    struct Row {
        QString left;
        QString sign;
        QString nakshatra;
        QString flag;
    };
    std::vector<Row> rows;
    {
        Row asc;
        asc.left = "As  上升";
        const int ascSign = static_cast<int>(std::floor(natalChart_.ascendantSidereal / 30.0)) % 12;
        const double ascWithin = natalChart_.ascendantSidereal - ascSign * 30.0;
        asc.sign = QString("%1 %2")
                       .arg(signNameCn(ascSign),
                            QString::fromStdString(jyotish::formatDmsAngle(ascWithin, 0)));
        const int ascNak = jyotish::Nakshatra::indexOf(natalChart_.ascendantSidereal);
        asc.nakshatra = QString("%1 %2")
                            .arg(QString::fromUtf8(jyotish::Nakshatra::info(ascNak).sanskrit))
                            .arg(jyotish::Nakshatra::padaOf(natalChart_.ascendantSidereal));
        rows.push_back(asc);

        static const char* abbr[] = {"Su", "Mo", "Me", "Ve", "Ma", "Ju", "Sa", "Ra", "Ke"};
        for (const auto& position : natalChart_.planets) {
            Row row;
            const int index = static_cast<int>(position.planet);
            row.left = QString("%1  %2")
                           .arg(QString::fromLatin1(index >= 0 && index < 9 ? abbr[index] : "?"),
                                planetChineseName(position.planet));
            row.sign = QString("%1 %2")
                           .arg(signNameCn(position.sign),
                                QString::fromStdString(
                                    jyotish::formatDmsAngle(position.degreesInSign, 0)));
            const int nak = jyotish::Nakshatra::indexOf(position.siderealLongitude);
            row.nakshatra = QString("%1 %2")
                                .arg(QString::fromUtf8(jyotish::Nakshatra::info(nak).sanskrit))
                                .arg(jyotish::Nakshatra::padaOf(position.siderealLongitude));
            row.flag = position.retrograde ? QString("逆行") : QString();
            rows.push_back(row);
        }
    }

    const int perColumn = static_cast<int>((rows.size() + 1) / 2);
    const double rowHeight = dpi * 0.18;
    const double headerHeight = dpi * 0.18;
    const double sectionHeight = dpi * 0.24;
    const double tableHeight = sectionHeight + headerHeight + perColumn * rowHeight + dpi * 0.12;

    // 剩余空间给星盘（要给下方的行星表留够高度）
    const double chartTop = y;
    const double available = area.bottom() - dpi * 0.26 - tableHeight - chartTop;
    double chartSide = std::min(area.width() * 0.96, available);
    if (chartSide < dpi * 1.2) chartSide = std::max(0.0, available);
    const QRectF chartRect(area.left() + (area.width() - chartSide) / 2.0, chartTop, chartSide,
                           chartSide);

    if (chartSide > 20.0 && chartWidget_ != nullptr) {
        const QRect source = chartWidget_->paperRect();
        if (!source.isEmpty()) {
            // 打印纸面保持干净：临时收起屏幕上的选中高亮，印完再恢复。
            const bool hadSelection = chartWidget_->hasSelection();
            const jyotish::Planet selected = chartWidget_->selectedPlanet();
            const bool hadHouse = chartWidget_->hasHouseSelection();
            const int selectedHouse = chartWidget_->selectedHouse();
            if (hadSelection) chartWidget_->clearSelection();
            if (hadHouse) chartWidget_->clearHouseSelection();
            const double scale = std::min(chartRect.width() / source.width(),
                                          chartRect.height() / source.height());
            const double drawnWidth = source.width() * scale;
            const double drawnHeight = source.height() * scale;
            painter.save();
            painter.setClipRect(chartRect);
            painter.fillRect(chartRect, Qt::white);
            painter.translate(chartRect.center());
            painter.scale(scale, scale);
            painter.translate(-drawnWidth / (2.0 * scale), -drawnHeight / (2.0 * scale));
            // render() 自己会把 sourceRegion 的左上角对到 targetOffset，这里不要再平移一次。
            chartWidget_->render(&painter, QPoint(0, 0), source, QWidget::DrawChildren);
            painter.restore();
            if (hadSelection) chartWidget_->setSelectedPlanet(selected, true);
            if (hadHouse) chartWidget_->setSelectedHouse(selectedHouse, true);
        }
    }

    // 表格：画在星盘下方
    const double tableY = chartRect.bottom() + dpi * 0.14;
    const double columnWidth = area.width() / 2.0;
    painter.setFont(sectionFont);
    painter.setPen(ink);
    painter.drawText(QRectF(area.left(), tableY, area.width(), sectionHeight),
                     Qt::AlignLeft | Qt::AlignVCenter, I18n::tr("行星位置"));
    const double headerY = tableY + sectionHeight;
    painter.setPen(QColor(118, 98, 76));
    for (int column = 0; column < 2; ++column) {
        const double x = area.left() + column * columnWidth;
        painter.drawText(QRectF(x, headerY, columnWidth * 0.26, headerHeight),
                         Qt::AlignLeft | Qt::AlignVCenter, "行星");
        painter.drawText(QRectF(x + columnWidth * 0.26, headerY, columnWidth * 0.46, headerHeight),
                         Qt::AlignLeft | Qt::AlignVCenter, "星座 / 度数");
        painter.drawText(QRectF(x + columnWidth * 0.72, headerY, columnWidth * 0.28, headerHeight),
                         Qt::AlignLeft | Qt::AlignVCenter, "星宿 / Pada");
    }
    painter.setPen(ink);
    painter.setFont(cellFont);
    for (std::size_t i = 0; i < rows.size(); ++i) {
        const int column = static_cast<int>(i) / perColumn;
        const int line = static_cast<int>(i) % perColumn;
        const double x = area.left() + column * columnWidth;
        const double rowY = headerY + headerHeight + line * rowHeight;
        const Row& row = rows[i];
        painter.drawText(QRectF(x, rowY, columnWidth * 0.26, rowHeight),
                         Qt::AlignLeft | Qt::AlignVCenter, row.left);
        painter.drawText(QRectF(x + columnWidth * 0.26, rowY, columnWidth * 0.46, rowHeight),
                         Qt::AlignLeft | Qt::AlignVCenter, row.sign);
        painter.drawText(QRectF(x + columnWidth * 0.72, rowY, columnWidth * 0.24, rowHeight),
                         Qt::AlignLeft | Qt::AlignVCenter,
                         row.flag.isEmpty() ? row.nakshatra
                                            : row.nakshatra + " " + row.flag);
    }

    // 页脚
    painter.setFont(tinyFont);
    painter.setPen(QColor(120, 110, 98));
    painter.drawText(QRectF(area.left(), area.bottom() - dpi * 0.14, area.width(), dpi * 0.14),
                     Qt::AlignRight | Qt::AlignVCenter,
                     QString("instar 印星　·　打印于 %1")
                         .arg(QDate::currentDate().toString("yyyy-MM-dd")));
}

// ─────────────────────────────────────────────────────────────────────────────
// 0.6 新增：页面入口、YOGA / Jaimini / 合盘 / 流年、背景与语言联动
// ─────────────────────────────────────────────────────────────────────────────

void MainWindow::showYogaTab() {
    if (dataTabs_ && yogaPage_) focusDataPage(yogaPage_);
}

void MainWindow::showJaiminiTab() {
    if (dataTabs_ && jaiminiPage_) focusDataPage(jaiminiPage_);
}

void MainWindow::showSynastryTab() {
    if (dataTabs_ && synastryPage_) focusDataPage(synastryPage_);
}

// 左右分栏比例：北方盘现在是 1.5 : 1 的横向矩形，右栏只需放得下行星表，
// 左栏给得宽一些；南方盘与北方盘等高，用同一比例即可。
void MainWindow::applySplitterSizes() {
    if (!splitter_ || splitter_->isHidden()) return;
    const bool isAnnual = dataTabs_ && dataTabs_->currentWidget() == annualPage_;
    if (isAnnual) {
        splitter_->setSizes(QList<int>{780, 480});
    } else {
        splitter_->setSizes(QList<int>{1155, 505});
    }
}

// 统一的页签切换入口：流年页会把其它页签隐起，QTabWidget 无法直接切到隐藏页，
// 所以每次先全部恢复可见再切，切完由 currentChanged 重新决定要不要再隐起。
void MainWindow::focusDataPage(QWidget* page) {
    if (!dataTabs_ || page == nullptr) return;
    const int target = dataTabs_->indexOf(page);
    if (target < 0) return;
    for (int i = 0; i < dataTabs_->count(); ++i) dataTabs_->setTabVisible(i, true);
    dataTabs_->setCurrentWidget(page);
}

// 回到本命盘：从流年 / 合盘这些「看盘」页切回行星页，盘面随之由流年圆盘
// 恢复成本命盘（页签信号里会清掉外圈），分盘也一并拉回 D1。
void MainWindow::showNatalTab() {
    if (dataTabs_ && planetTable_) focusDataPage(planetTable_);
    if (currentVarga_ != 1) setVarga(1);
}

void MainWindow::showAnnualTab() {
    if (dataTabs_ && annualPage_) focusDataPage(annualPage_);
    // 已停在流年页时页签信号不会触发，这里仍保证外圈数据为当前时间。
    updateTransitOverlay();
}

void MainWindow::stepTransitDate(int steps) {
    // 按跨度或箭头手动移动即退出实时跟随，时刻停在移动后的那一格。
    if (transitLive_ || (transitNowButton_ && transitNowButton_->isChecked())) {
        transitLive_ = false;
        if (transitLiveTimer_) transitLiveTimer_->stop();
        if (transitNowButton_) {
            const QSignalBlocker blocker(transitNowButton_);
            transitNowButton_->setChecked(false);
        }
    }
    const QDate date = transitRefDate_.isValid() ? transitRefDate_ : QDate::currentDate();
    const QTime moment = transitRefTime_.isValid()
                             ? transitRefTime_
                             : QTime(birthData_.hour, birthData_.minute,
                                     static_cast<int>(birthData_.second));
    QDateTime moved(date, moment);
    switch (transitStep_) {
        case 0: moved = moved.addYears(10 * steps); break;   // 十年
        case 2: moved = moved.addMonths(steps); break;       // 月
        case 3: moved = moved.addDays(steps); break;         // 日
        case 4: moved = moved.addSecs(3600 * steps); break;  // 时
        case 5: moved = moved.addSecs(60 * steps); break;    // 分
        case 1:
        default: moved = moved.addYears(steps); break;       // 年
    }
    transitRefDate_ = moved.date();
    // 时 / 分档位要真正改钟点，所以这里把时刻固定下来。
    transitRefTime_ = moved.time();
    updateTransitOverlay();
}

// 自动运行的节拍：跟跨度挂钩，跨度越细节拍越快。年 3s、月 3s、日 2s、时/分 1s。
int MainWindow::transitAutoIntervalMs() const {
    static const int perStep[6] = {5000, 3000, 3000, 2000, 1000, 1000};
    const int step = std::clamp(transitStep_, 0, 5);
    return perStep[step];
}

void MainWindow::startTransitAutoRun() {
    if (transitAuto_ || transitAutoTimer_ == nullptr) return;
    transitAuto_ = true;
    // 环境变量只给测试用：一旦设置就统一按它跑，忽略跨度表。
    const int forced = qEnvironmentVariableIntValue("JYOTISH_TRANSIT_AUTO_MS");
    const int intervalMs = forced > 0 ? forced : transitAutoIntervalMs();
    transitAutoTimer_->setInterval(intervalMs);
    if (transitNextButton_) {
        transitNextButton_->setText("▶▶");
        transitNextButton_->setToolTip(I18n::tr("自动运行中，点一下暂停"));
    }
    if (transitAutoLabel_) {
        transitAutoLabel_->setText(
            I18n::tr("自动 %1s").arg(static_cast<double>(intervalMs) / 1000.0));
        transitAutoLabel_->setVisible(true);
    }
    transitAutoTimer_->start();
    statusBar()->showMessage(
        I18n::tr("按当前跨度每 %1 秒自动前进（点 ▶ 暂停）")
            .arg(static_cast<double>(intervalMs) / 1000.0));
}

void MainWindow::stopTransitAutoRun() {
    if (!transitAuto_) return;
    transitAuto_ = false;
    if (transitAutoTimer_) transitAutoTimer_->stop();
    if (transitNextButton_) {
        transitNextButton_->setText("▶");
        transitNextButton_->setToolTip(I18n::tr("按所选跨度前进一格；连点三下自动运行"));
    }
    if (transitAutoLabel_) transitAutoLabel_->setVisible(false);
}

std::vector<jyotish::DashaPeriod> MainWindow::dashaChainAt(double julianDay) const {
    double moonLongitude = 0.0;
    for (const auto& position : natalChart_.planets) {
        if (position.planet == jyotish::Planet::Moon) {
            moonLongitude = position.siderealLongitude;
            break;
        }
    }
    jyotish::VimshottariDasha vimshottari;
    return vimshottari.chainAt(julianDay, natalChart_.julianDayUT, moonLongitude);
}

void MainWindow::updateTransitOverlay() {
    if (!chartReady_ || !chartWidget_) return;

    // 参考时刻：竖条推动的日期 + 参考钟点。参考钟点有效时精确到秒（「当前」按钮会写入
    // 系统此刻），否则沿用出生钟点，保持旧行为。
    const QDate date = transitRefDate_.isValid() ? transitRefDate_ : QDate::currentDate();
    transitRefDate_ = date;
    const QTime moment = transitRefTime_.isValid()
                             ? transitRefTime_
                             : QTime(birthData_.hour, birthData_.minute,
                                     static_cast<int>(birthData_.second));
    jyotish::BirthData sample = birthData_;
    sample.year = date.year();
    sample.month = date.month();
    sample.day = date.day();
    sample.hour = moment.hour();
    sample.minute = moment.minute();
    sample.second = moment.second();
    const double jd = jyotish::localToJulianDayUT(sample);
    const QString timeText = moment.toString("HH:mm:ss");

    if (transitBarDate_ != nullptr) {
        transitBarDate_->setText(date.toString("yyyy-MM-dd") + "\n" + timeText);
    }
    if (annualRefLabel_ != nullptr) {
        annualRefLabel_->setText(I18n::tr(QStringLiteral("参考时刻")) + "：" +
                                 date.toString("yyyy-MM-dd") + " " + timeText);
    }

    // 实时跟随每秒刷新一次，表格单元格复用、只改文字，避免整表重建的闪烁。
    auto setCell = [](QTableWidget* table, int row, int column, const QString& text) {
        if (table == nullptr) return;
        QTableWidgetItem* item = table->item(row, column);
        if (item == nullptr) {
            table->setItem(row, column, new QTableWidgetItem(text));
        } else if (item->text() != text) {
            item->setText(text);
        }
    };

    jyotish::VedicCalculator calculator(ephemerisPath_, birthData_.ayanamsa);
    try {
        const auto positions = calculator.computeTransitPositions(jd);
        chartWidget_->setTransitOverlay(positions);

        // 行运明细：行星 / 度数 / 星座 / 星宿 / 相对本命上升的宫位 / 状态。
        if (annualTransitTable_ != nullptr) {
            const int ascSign =
                static_cast<int>(std::floor(natalChart_.ascendantSidereal / 30.0)) % 12;
            const int rows = static_cast<int>(positions.size());
            if (annualTransitTable_->rowCount() != rows) annualTransitTable_->setRowCount(rows);
            for (int row = 0; row < static_cast<int>(positions.size()); ++row) {
                const auto& position = positions[static_cast<std::size_t>(row)];
                const int house = ((position.sign - ascSign) % 12 + 12) % 12 + 1;
                const int degrees = static_cast<int>(std::floor(position.degreesInSign));
                const int minutes = static_cast<int>(
                    std::floor((position.degreesInSign - degrees) * 60.0));
                const int nakshatra = jyotish::Nakshatra::indexOf(position.siderealLongitude);
                const QStringList cells = {
                    planetChineseName(position.planet),
                    QString("%1:%2").arg(degrees, 2, 10, QChar('0')).arg(
                        minutes, 2, 10, QChar('0')),
                    I18n::tr(signNameCn(position.sign)),
                    QString::fromStdString(jyotish::Nakshatra::info(nakshatra).sanskrit),
                    QString::number(house),
                    position.retrograde ? I18n::tr(QStringLiteral("逆行")) : QString("-")};
                for (int column = 0; column < cells.size(); ++column) {
                    setCell(annualTransitTable_, row, column, cells[column]);
                }
            }
        }

        // 五级大运链：圆心写成 Ve-Ra-Su-Ve-Sa，右侧表逐级列出起止。
        const std::vector<jyotish::DashaPeriod> chain = dashaChainAt(jd);
        QStringList abbreviations;
        for (const auto& period : chain) abbreviations << dashaAbbreviation(period.lord);

        if (annualDashaTable_ != nullptr) {
            const int rows = static_cast<int>(chain.size());
            if (annualDashaTable_->rowCount() != rows) annualDashaTable_->setRowCount(rows);
            for (int row = 0; row < static_cast<int>(chain.size()); ++row) {
                const auto& period = chain[static_cast<std::size_t>(row)];
                const QStringList cells = {
                    dashaLevelName(row),
                    planetChineseName(period.lord),
                    QString("%1-%2-%3")
                        .arg(period.startYear, 4, 10, QChar('0'))
                        .arg(period.startMonth, 2, 10, QChar('0'))
                        .arg(period.startDay, 2, 10, QChar('0')),
                    QString("%1-%2-%3")
                        .arg(period.endYear, 4, 10, QChar('0'))
                        .arg(period.endMonth, 2, 10, QChar('0'))
                        .arg(period.endDay, 2, 10, QChar('0'))};
                for (int column = 0; column < cells.size(); ++column) {
                    setCell(annualDashaTable_, row, column, cells[column]);
                }
            }
        }

        const QString caption = date.toString("yyyy-MM-dd") + "\n" + timeText + "\n" +
                                abbreviations.join('-');
        chartWidget_->setTransitCaption(caption);
    } catch (const std::exception&) {
        chartWidget_->clearTransitOverlay();
    }
}

void MainWindow::refreshYogaMenu() {
    if (!yogaMenu_) return;
    while (yogaMenu_->actions().size() > 2) {
        // 必须真正删除，只 removeAction 会让旧译文对象留在菜单里。
        QAction* stale = yogaMenu_->actions().constLast();
        yogaMenu_->removeAction(stale);
        stale->deleteLater();
    }
    for (const auto& entry : yogaReport_.entries) {
        const QString name = I18n::tr(QString::fromStdString(entry.name));
        auto* action = yogaMenu_->addAction(name);
        connect(action, &QAction::triggered, this, &MainWindow::showYogaTab);
    }
}

void MainWindow::updateYoga() {
    if (!chartReady_ || !yogaTable_) return;
    yogaReport_ = jyotish::YogaCalculator::compute(natalChart_);
    yogaTable_->setRowCount(static_cast<int>(yogaReport_.entries.size()));
    // 构成与说明是按数值动态拼出的句子，走不了映射表，core 层已同时生成中英两版。
    const bool chinese = I18n::language() == I18n::Language::Chinese;
    for (int row = 0; row < static_cast<int>(yogaReport_.entries.size()); ++row) {
        const auto& entry = yogaReport_.entries[row];
        const QStringList cells = {
            I18n::tr(QString::fromStdString(entry.name)),
            QString::fromStdString(entry.sanskrit),
            QString::fromStdString(chinese ? entry.composition : entry.compositionEn),
            QString::fromStdString(chinese ? entry.verdict : entry.verdictEn)};
        for (int column = 0; column < cells.size(); ++column) {
            yogaTable_->setItem(row, column, new QTableWidgetItem(cells[column]));
        }
    }
    refreshYogaMenu();
}

void MainWindow::updateJaimini() {
    if (!chartReady_ || !jaiminiTable_) return;
    jaiminiReport_ = jyotish::JaiminiCalculator::compute(natalChart_);
    int row = 0;
    const int total = static_cast<int>(jaiminiReport_.karakas.size() +
                                       jaiminiReport_.aspects.size() +
                                       jaiminiReport_.yogas.size());
    jaiminiTable_->setRowCount(total);
    auto put = [this](int r, const QStringList& cells) {
        for (int column = 0; column < cells.size(); ++column) {
            jaiminiTable_->setItem(r, column, new QTableWidgetItem(cells[column]));
        }
    };
    auto signNames = [this](const std::vector<int>& signs) {
        QStringList names;
        for (int sign : signs) names << signNameCn(sign);
        return names.join("、");
    };

    for (const auto& entry : jaiminiReport_.karakas) {
        const QString name = planetChineseName(entry.planet) + " · " +
                             QString::fromStdString(entry.sanskrit);
        put(row++, {I18n::tr("Charakaraka（自性 karaka）"),
                    I18n::tr(QString::fromStdString(entry.role)),
                    signNameCn(entry.sign) + " " +
                        QString::number(entry.degrees, 'f', 2) + "°",
                    I18n::tr("按恒星黄经由高到低排列")});
    }
    for (const auto& entry : jaiminiReport_.aspects) {
        put(row++, {I18n::tr("Jaimini 相位"), planetChineseName(entry.planet),
                    signNameCn(entry.sign) + " → " + signNames(entry.aspectedSigns),
                    I18n::tr("动宫 4/7/10，定宫 5/8/11，双宫 3/6/9")});
    }
    for (const auto& entry : jaiminiReport_.yogas) {
        put(row++, {I18n::tr("Jaimini 瑜伽"),
                    I18n::tr(QString::fromStdString(entry.name)),
                    I18n::language() == I18n::Language::Chinese
                        ? I18n::tr(QString::fromStdString(entry.detail))
                        : QString::fromStdString(entry.detailEn),
                    QString::fromStdString(entry.sanskrit)});
    }
}

namespace {

QString relationText(int fromSign, int toSign) {
    const int house = ((toSign - fromSign) % 12 + 12) % 12 + 1;
    if (house == 1) return I18n::tr("同宫");
    if (house == 4 || house == 7 || house == 10) return I18n::tr("角宫");
    if (house == 5 || house == 9) return I18n::tr("三合宫");
    if (house == 2 || house == 11) return I18n::tr("财宫");
    if (house == 6 || house == 8 || house == 12) return I18n::tr("困难宫");
    return I18n::tr("其他宫");
}

int planetSign(const jyotish::NatalChart& chart, jyotish::Planet planet) {
    for (const auto& position : chart.planets) {
        if (position.planet == planet) return position.sign;
    }
    return -1;
}

}  // namespace

void MainWindow::updateSynastry() {
    if (!synastryNote_ || !synastryTable_) return;
    if (!chartReady_ || !secondChartReady_) {
        synastryNote_->setText(I18n::tr("未载入第二张盘"));
        synastryTable_->setRowCount(0);
        return;
    }
    const int asc1 = static_cast<int>(std::floor(natalChart_.ascendantSidereal / 30.0)) % 12;
    const int asc2 = static_cast<int>(std::floor(secondChart_.ascendantSidereal / 30.0)) % 12;
    const int moon1 = planetSign(natalChart_, jyotish::Planet::Moon);
    const int moon2 = planetSign(secondChart_, jyotish::Planet::Moon);

    const jyotish::Planet planets[] = {
        jyotish::Planet::Sun, jyotish::Planet::Moon, jyotish::Planet::Mercury,
        jyotish::Planet::Venus, jyotish::Planet::Mars, jyotish::Planet::Jupiter,
        jyotish::Planet::Saturn, jyotish::Planet::Rahu, jyotish::Planet::Ketu};
    synastryTable_->setRowCount(static_cast<int>(std::size(planets)));
    for (int row = 0; row < static_cast<int>(std::size(planets)); ++row) {
        const jyotish::Planet planet = planets[row];
        const int s1 = planetSign(natalChart_, planet);
        const int s2 = planetSign(secondChart_, planet);
        const int house = s2 >= 0 ? ((s2 - asc1) % 12 + 12) % 12 + 1 : 0;
        const QStringList cells = {
            planetChineseName(planet),
            s1 >= 0 ? signNameCn(s1) : QString("—"),
            s2 >= 0 ? signNameCn(s2) : QString("—"),
            house > 0 ? QString::number(house) : QString("—"),
            s2 >= 0 ? relationText(asc1, s2) : QString("—")};
        for (int column = 0; column < cells.size(); ++column) {
            synastryTable_->setItem(row, column, new QTableWidgetItem(cells[column]));
        }
    }

    const int moonHouse = moon2 >= 0 ? ((moon2 - moon1) % 12 + 12) % 12 + 1 : 0;
    const int ascHouse = asc2 >= 0 ? ((asc2 - asc1) % 12 + 12) % 12 + 1 : 0;
    synastryNote_->setText(
        I18n::tr("月亮关系：第一盘月亮在第 %1 宫见第二盘月亮（%2）；"
                 "第二盘上升落第一盘第 %3 宫（%4）。")
            .arg(moonHouse)
            .arg(relationText(moon1, moon2))
            .arg(ascHouse)
            .arg(relationText(asc1, asc2)));
}

void MainWindow::updateAnnual() {
    // 流年页的内容全部由参考时刻驱动：只在停在流年页时重算，避免影响其它页面。
    if (!chartReady_) return;
    if (dataTabs_ && annualPage_ && dataTabs_->currentWidget() == annualPage_) {
        updateTransitOverlay();
    }
}

void MainWindow::updateCurrentEphemeris() {
    if (!chartReady_ || !currentEpheTable_) return;
    jyotish::BirthData sample = birthData_;
    const QDate today = QDate::currentDate();
    sample.year = today.year();
    sample.month = today.month();
    sample.day = today.day();
    sample.hour = 12;
    sample.minute = 0;
    const double jd = jyotish::localToJulianDayUT(sample);
    jyotish::VedicCalculator calculator(ephemerisPath_, birthData_.ayanamsa);
    const auto positions = calculator.computeTransitPositions(jd);
    currentEpheTable_->setRowCount(static_cast<int>(positions.size()));
    for (int row = 0; row < static_cast<int>(positions.size()); ++row) {
        const auto& position = positions[row];
        const int nak = jyotish::Nakshatra::indexOf(position.siderealLongitude);
        const QStringList cells = {
            planetChineseName(position.planet),
            signNameCn(position.sign),
            QString::fromStdString(jyotish::formatDmsAngle(position.degreesInSign, 0)),
            nakshatraNameForLang(nak),
            position.retrograde ? I18n::tr("是") : I18n::tr("否"),
            QString::number(position.speed, 'f', 4)};
        for (int column = 0; column < cells.size(); ++column) {
            currentEpheTable_->setItem(row, column, new QTableWidgetItem(cells[column]));
        }
    }
}

void MainWindow::applyCurrentLanguage(I18n::Language language) {
    if (languageGroup_) {
        for (QAction* action : languageGroup_->actions()) {
            action->setChecked(action->data().toInt() == static_cast<int>(language));
        }
    }
    I18n::setLanguage(language);
    I18n::apply(this);
    if (chartWidget_) chartWidget_->refreshLanguage();
    if (chartReady_) {
        updateYoga();
        updateJaimini();
        updateSynastry();
        updateAnnual();
        // 这几个页面的表格与说明是按需现算的（含飞船/行星名、宫位、吉凶等拼接文案），
        // 不在控件树里，必须在切语言后整页重出一遍。
        updateAshtakavarga();
        updateDashaTimeline();
        updateTransit();
        // 行运明细表的单元格不参与统一的表头翻译，切语言时按当前语言重填。
        if (dataTabs_ && dataTabs_->currentWidget() == annualPage_) updateTransitOverlay();
        updateCurrentEphemeris();
        updateEphemeris();
        updateInfoBar();
        // 行星表的「逆行」列是是/否文本，同样不在控件树里，按当前语言重填。
        if (planetTable_ != nullptr) {
            const int rows = qMin(planetTable_->rowCount(),
                                  static_cast<int>(natalChart_.planets.size()));
            for (int row = 0; row < rows; ++row) {
                if (QTableWidgetItem* item = planetTable_->item(row, 5)) {
                    item->setText(natalChart_.planets[row].retrograde ? I18n::tr("是")
                                                                     : I18n::tr("否"));
                }
            }
        }
        // 状态栏的分盘说明不是子控件，I18n::apply 覆盖不到，按当前语言重出一遍。
        if (statusBar()) statusBar()->showMessage(vargaInfoText());
    }
    // 动态重写的表头/文案再统一过一遍。
    I18n::apply(this);
}

void MainWindow::openSecondChart() {
    const QString path = QFileDialog::getOpenFileName(
        this, I18n::tr("载入第二张盘…"), currentFilePath_,
        "Jyotish Studio 存档 (*.jys);;星盘文件 (*.jys *.jhd *.xml);;所有文件 (*)");
    if (path.isEmpty()) return;
    jyotish::ChartRecord record;
    std::string error;
    if (!jyotish::ChartFile::load(path.toStdString(), record, error)) {
        QMessageBox::warning(this, I18n::tr("打开失败"), QString::fromStdString(error));
        return;
    }
    try {
        jyotish::VedicCalculator calculator(ephemerisPath_, record.data.ayanamsa);
        secondChart_ = calculator.computeNatalChart(record.data);
        secondChartReady_ = true;
        updateSynastry();
        showSynastryTab();
    } catch (const std::exception& e) {
        QMessageBox::critical(this, I18n::tr("计算失败"), e.what());
    }
}

void MainWindow::enterSecondChart() {
    jyotish::BirthData data = birthData_;
    BirthDataDialog dialog(data, placeLabel_, timezoneId_, this);
    if (dialog.exec() != QDialog::Accepted) return;
    data = dialog.result();
    try {
        jyotish::VedicCalculator calculator(ephemerisPath_, data.ayanamsa);
        secondChart_ = calculator.computeNatalChart(data);
        secondChartReady_ = true;
        updateSynastry();
        showSynastryTab();
    } catch (const std::exception& e) {
        QMessageBox::critical(this, I18n::tr("计算失败"), e.what());
    }
}

void MainWindow::showChartContextMenu(const QPoint& globalPos) {
    QMenu menu(this);
    auto* south = menu.addAction(I18n::tr("南方排盘"));
    auto* north = menu.addAction(I18n::tr("北方排盘"));
    south->setCheckable(true);
    north->setCheckable(true);
    const bool transit = chartWidget_->hasTransitOverlay();
    south->setChecked(chartWidget_->style() == ChartWidget::Style::SouthIndian);
    north->setChecked(chartWidget_->style() == ChartWidget::Style::NorthIndian);
    // 流年盘是圆形多环盘（内本命 / 外流年），南北排盘样式对它无效。
    south->setEnabled(!transit);
    north->setEnabled(!transit);
    if (transit) {
        south->setChecked(false);
        north->setChecked(false);
    }
    connect(south, &QAction::triggered, this, [this] {
        chartWidget_->setStyle(ChartWidget::Style::SouthIndian);
        applySplitterSizes();
    });
    connect(north, &QAction::triggered, this, [this] {
        chartWidget_->setStyle(ChartWidget::Style::NorthIndian);
        applySplitterSizes();
    });

    auto* vargaMenu = menu.addMenu(I18n::tr("分区"));
    for (const auto& info : jyotish::VargaCalculator::supportedDivisions()) {
        auto* action = vargaMenu->addAction(
            QString("D%1  %2").arg(info.division).arg(QString::fromStdString(info.sanskritName)));
        action->setCheckable(true);
        action->setChecked(info.division == currentVarga_);
        connect(action, &QAction::triggered, this,
                [this, division = info.division] { setVarga(division); });
    }
    menu.addSeparator();
    menu.addAction(I18n::tr("YOGA"), this, &MainWindow::showYogaTab);

    // 派生盘（以行星为上升）状态下提供恢复入口；非派生时保留但禁用，保持入口可见。
    auto* restoreAsc = menu.addAction(I18n::tr("恢复本命上升"), this,
                                      &MainWindow::restoreNatalAscendant);
    if (!grahaLagnaActive_) restoreAsc->setEnabled(false);

    auto* settingsMenu = menu.addMenu(I18n::tr("设置"));
    auto* languageMenu = settingsMenu->addMenu(I18n::tr("语言"));
    const I18n::Language languages[] = {I18n::Language::Chinese, I18n::Language::English,
                                        I18n::Language::Sanskrit};
    for (I18n::Language language : languages) {
        auto* action = languageMenu->addAction(I18n::languageName(language));
        action->setCheckable(true);
        action->setChecked(language == I18n::language());
        connect(action, &QAction::triggered, this, [this, language] {
            applyCurrentLanguage(language);
        });
    }
    I18n::applyMenu(&menu);
    menu.exec(globalPos);
}

void MainWindow::showPlanetContextMenu(jyotish::Planet planet, const QPoint& globalPos) {
    if (!chartReady_) return;
    QMenu menu(this);
    menu.addAction(I18n::tr("以此行星为上升排盘 · %1")
                       .arg(QString::fromStdString(jyotish::planetName(planet))),
                   this, [this, planet] { setPlanetAsAscendant(planet); });
    // 「恢复本命上升」常驻菜单：派生时可用，本命态下禁用但可见，避免用户找不到入口。
    menu.addSeparator();
    auto* restore = menu.addAction(I18n::tr("恢复本命上升"), this,
                                   &MainWindow::restoreNatalAscendant);
    if (!grahaLagnaActive_) restore->setEnabled(false);
    I18n::applyMenu(&menu);
    menu.exec(globalPos);
}

void MainWindow::setPlanetAsAscendant(jyotish::Planet planet) {
    if (!chartReady_ || planet == jyotish::Planet::Ascendant) return;

    // 在该行星的恒星黄经处设定新的上升点，其余行星位置、出生资料、岁差全部不变。
    // 宫位随之上移，这正是 Graha Lagna（以某行星为上升）的做法。
    double planetLongitude = 0.0;
    bool found = false;
    for (const auto& position : natalChart_.planets) {
        if (position.planet == planet) {
            planetLongitude = position.siderealLongitude;
            found = true;
            break;
        }
    }
    if (!found) return;

    if (!grahaLagnaActive_) {
        // 首次派生：留住本命盘；若已处于派生态，则从原始盘重新派生，避免叠加偏差。
        natalChartOriginal_ = natalChart_;
    }
    grahaLagnaActive_ = true;
    grahaLagnaPlanet_ = planet;
    natalChart_ = natalChartOriginal_;
    natalChart_.ascendantSidereal = planetLongitude;

    // 上升星座随之确定；分盘上升等由 VargaCalculator 依据 natalChart_ 重算。
    refreshChartViews();
    if (chartWidget_) {
        chartWidget_->setAscendantLongitude(natalChart_.ascendantSidereal);
    }
}

void MainWindow::restoreNatalAscendant() {
    if (!chartReady_ || !grahaLagnaActive_) return;
    natalChart_ = natalChartOriginal_;
    grahaLagnaActive_ = false;
    refreshChartViews();
    if (chartWidget_) {
        chartWidget_->setAscendantLongitude(natalChart_.ascendantSidereal);
    }
}

void MainWindow::setChartStyleByName(const QString& name) {
    const QString key = name.trimmed().toLower();
    if (!chartWidget_) return;
    if (key == "south" || key == "s" || key == "南" || key == "南方") {
        chartWidget_->setStyle(ChartWidget::Style::SouthIndian);
        applySplitterSizes();
    } else if (key == "north" || key == "n" || key == "北" || key == "北方") {
        chartWidget_->setStyle(ChartWidget::Style::NorthIndian);
        applySplitterSizes();
    }
}

void MainWindow::setLanguageByName(const QString& name) {
    const QString key = name.trimmed().toLower();
    if (key == "en" || key == "english" || key == "英") {
        applyCurrentLanguage(I18n::Language::English);
    } else if (key == "sa" || key == "sk" || key == "sanskrit" || key == "梵") {
        applyCurrentLanguage(I18n::Language::Sanskrit);
    } else if (key == "zh" || key == "cn" || key == "chinese" || key == "中") {
        applyCurrentLanguage(I18n::Language::Chinese);
    }
}
