#include "ChartWidget.h"

#include <algorithm>
#include <cmath>

#include <QBrush>
#include <QContextMenuEvent>
#include <QFile>
#include <QFontMetricsF>
#include <QLinearGradient>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPalette>
#include <QPen>
#include <QPointF>
#include <QPolygonF>
#include <QRectF>
#include <QStringList>
#include <QTimer>
#include <QToolTip>

#include "I18n.h"
#include "Theme.h"
#include "core/Nakshatra.h"
#include "core/VargaCalculator.h"

namespace {

// ── 盘面配色：天空蓝底 + 蓝灰墨线，与全局背景同源 ───────────────────────
const QColor kPaperTop(235, 246, 255);
const QColor kPaperBottom(218, 235, 249);
const QColor kInk = QColor(35, 63, 89);
const QColor kLine(127, 168, 201);
const QColor kNumber(110, 150, 184);
const QColor kPickGold(198, 152, 40);

// 自然吉凶对应的强色与浅底。
const QColor kBenefic(24, 132, 73);
const QColor kMalefic(176, 58, 46);
const QColor kNeutral(183, 149, 11);
const QColor kBeneficWash(214, 240, 223);
const QColor kMaleficWash(248, 219, 213);
const QColor kNeutralWash(250, 240, 200);

// 盘面顶部标题（D1 Rashi / 内本命外流年）占用的高度。标题字号放大后
// 需要更多竖直空间，绘制与盘面定位共用这一个值。
const double kChartTitleHeight = 38.0;

// 星座名（中文原文，经 I18n 翻译成当前语言）。
QString signNameLocal(int sign) {
    static const char* names[12] = {
        "白羊", "金牛", "双子", "巨蟹", "狮子", "处女",
        "天秤", "天蝎", "射手", "摩羯", "水瓶", "双鱼"};
    if (sign < 0 || sign > 11) return QString();
    return I18n::tr(QString::fromUtf8(names[sign]));
}

QString planetAbbreviation(jyotish::Planet planet) {
    switch (planet) {
        case jyotish::Planet::Sun: return "Su";
        case jyotish::Planet::Moon: return "Mo";
        case jyotish::Planet::Mercury: return "Me";
        case jyotish::Planet::Venus: return "Ve";
        case jyotish::Planet::Mars: return "Ma";
        case jyotish::Planet::Jupiter: return "Ju";
        case jyotish::Planet::Saturn: return "Sa";
        case jyotish::Planet::Rahu: return "Ra";
        case jyotish::Planet::Ketu: return "Ke";
        case jyotish::Planet::Ascendant: return "As";
    }
    return "?";
}

// 行星自身的配色（未选中时的常态）。
QColor planetInk(jyotish::Planet planet) {
    switch (planet) {
        case jyotish::Planet::Sun: return QColor(196, 62, 44);
        case jyotish::Planet::Moon: return QColor(52, 62, 78);
        case jyotish::Planet::Mercury: return QColor(30, 132, 73);
        case jyotish::Planet::Venus: return QColor(142, 68, 173);
        case jyotish::Planet::Mars: return QColor(192, 57, 43);
        case jyotish::Planet::Jupiter: return QColor(198, 128, 20);
        case jyotish::Planet::Saturn: return QColor(31, 78, 121);
        case jyotish::Planet::Rahu: return QColor(93, 109, 126);
        case jyotish::Planet::Ketu: return QColor(139, 74, 43);
        case jyotish::Planet::Ascendant: return QColor(110, 75, 42);
    }
    return kInk;
}

// 「Purva Phalguni」→「PPh」，「Rohini」→「Roh」。
// 与 Shri Jyoti Star 的宿缩写习惯一致，便于对照纸质盘。
QString nakshatraAbbreviation(const char* name) {
    const QString text = QString::fromUtf8(name);
    const QStringList parts = text.split(' ', Qt::SkipEmptyParts);
    if (parts.size() >= 2) {
        const QString second = parts[1];
        if (second.size() >= 2) {
            return parts[0].left(1).toUpper() + second.left(1).toUpper() +
                   second.mid(1, 1).toLower();
        }
    }
    return text.left(3);
}

// ── 宫主星与庙旺入弱 ───────────────────────────────────────────────────
// 星座主管星（罗睺、计都不主星座，故永远不会成为宫主星）。
jyotish::Planet signLord(int sign) {
    static const jyotish::Planet lords[12] = {
        jyotish::Planet::Mars,   jyotish::Planet::Venus,  jyotish::Planet::Mercury,
        jyotish::Planet::Moon,   jyotish::Planet::Sun,    jyotish::Planet::Mercury,
        jyotish::Planet::Venus,  jyotish::Planet::Mars,   jyotish::Planet::Jupiter,
        jyotish::Planet::Saturn, jyotish::Planet::Saturn, jyotish::Planet::Jupiter};
    return lords[((sign % 12) + 12) % 12];
}

// 擢升星座；-1 表示不计（罗睺、计都不参与庙旺判定）。
int exaltationSign(jyotish::Planet planet) {
    switch (planet) {
        case jyotish::Planet::Sun: return 0;      // 白羊
        case jyotish::Planet::Moon: return 1;     // 金牛
        case jyotish::Planet::Mars: return 9;     // 摩羯
        case jyotish::Planet::Mercury: return 5;  // 处女
        case jyotish::Planet::Jupiter: return 3;  // 巨蟹
        case jyotish::Planet::Venus: return 11;   // 双鱼
        case jyotish::Planet::Saturn: return 6;   // 天秤
        default: return -1;
    }
}

// 该行星是否「入庙」（含摩羯、水瓶这类双主星的另一半本宫）。
bool ownsSign(jyotish::Planet planet, int sign) {
    if (sign < 0 || sign > 11) return false;
    switch (planet) {
        case jyotish::Planet::Sun: return sign == 4;
        case jyotish::Planet::Moon: return sign == 1 || sign == 3;
        case jyotish::Planet::Mars: return sign == 0 || sign == 7;
        case jyotish::Planet::Mercury: return sign == 2 || sign == 5;
        case jyotish::Planet::Jupiter: return sign == 8 || sign == 11;
        case jyotish::Planet::Venus: return sign == 1 || sign == 6;
        case jyotish::Planet::Saturn: return sign == 9 || sign == 10;
        default: return false;
    }
}

// 12 个宫的多边形（相对坐标，0..1），北印度式布局：
// 正方形 + 内接菱形 + 两条对角线，把盘面切成 12 个三角形/四边形。
struct Cell {
    QPolygonF poly;
    QPointF centroid;      // 行星文字的中心
    QPointF numberAnchor;  // 宫位数字：最靠近中心的内角
};

const std::array<Cell, 12>& cells() {
    static const std::array<Cell, 12> table = [] {
        const QPointF tl(0.0, 0.0), mt(0.5, 0.0), tr(1.0, 0.0);
        const QPointF mr(1.0, 0.5), br(1.0, 1.0), mb(0.5, 1.0);
        const QPointF bl(0.0, 1.0), ml(0.0, 0.5);
        const QPointF c(0.5, 0.5), a(0.25, 0.25), b(0.75, 0.25);
        const QPointF d(0.75, 0.75), e(0.25, 0.75);

        const std::array<QPolygonF, 12> polys = {
            QPolygonF{mt, b, c, a},   // 1  中央上
            QPolygonF{tl, mt, a},     // 2  左上角
            QPolygonF{tl, a, ml},     // 3  左上侧
            QPolygonF{a, c, e, ml},   // 4  中央左
            QPolygonF{ml, e, bl},     // 5  左下侧
            QPolygonF{bl, e, mb},     // 6  左下角
            QPolygonF{e, c, d, mb},   // 7  中央下
            QPolygonF{mb, d, br},     // 8  右下角
            QPolygonF{br, d, mr},     // 9  右下侧
            QPolygonF{c, b, mr, d},   // 10 中央右
            QPolygonF{mr, b, tr},     // 11 右上侧
            QPolygonF{tr, b, mt},     // 12 右上角
        };

        const QPointF center(0.5, 0.5);
        std::array<Cell, 12> out;
        for (std::size_t i = 0; i < polys.size(); ++i) {
            Cell cell;
            cell.poly = polys[i];
            QPointF sum;
            for (const QPointF& point : polys[i]) sum += point;
            const double count = static_cast<double>(polys[i].size());
            cell.centroid = QPointF(sum.x() / count, sum.y() / count);

            QPointF near = polys[i][0];
            double nearDistance = 1e9;
            for (const QPointF& point : polys[i]) {
                const double dx = point.x() - center.x();
                const double dy = point.y() - center.y();
                const double distance = dx * dx + dy * dy;
                if (distance < nearDistance) {
                    nearDistance = distance;
                    near = point;
                }
            }
            // 从内角朝宫中心挪一点点：数字落在宫内、又不压住宫界。
            // 中央四宫（1/4/7/10）的内角就是盘心，完全不挪会四字重叠，
            // 挪多了又离开角——0.18 是实测既不叠线、又贴着角的位置。
            cell.numberAnchor = near + (cell.centroid - near) * 0.18;
            out[i] = cell;
        }
        return out;
    }();
    return table;
}

// 南印度式：星座格固定不动，中央 2×2 合并为空白区。
// 与常见南印度盘一致（以巨蟹上升为例）：
//   双鱼 白羊 金牛 双子
//   水瓶 [   ]   巨蟹
//   摩羯 [   ]   狮子
//   射手 天蝎 天秤 处女
const std::array<Cell, 16>& southCells() {
    static const std::array<Cell, 16> table = [] {
        std::array<Cell, 16> out;
        for (int row = 0; row < 4; ++row) {
            for (int col = 0; col < 4; ++col) {
                Cell cell;
                const double x = col / 4.0, y = row / 4.0;
                cell.poly = QPolygonF{
                    QPointF(x, y), QPointF(x + 0.25, y),
                    QPointF(x + 0.25, y + 0.25), QPointF(x, y + 0.25)};
                cell.centroid = QPointF(x + 0.125, y + 0.125);
                cell.numberAnchor = QPointF(x + 0.055, y + 0.085);
                out[row * 4 + col] = cell;
            }
        }
        return out;
    }();
    return table;
}

// 南印度盘：星座（0=白羊）→ 4×4 网格序号（row*4+col）。
// 参考排布（巨蟹上升时）：
//   11 0  1  2
//   10       3
//   9        4
//   8  7  6  5
// 与截图「顶行 Dharma/Karma/Labha/Vyaya → 右列 Tanu/Dhanu/Sahaja →
// 底行 Ari/Putra/Bandhu/Sahaja → 左列 Yuvati/Randhra」一致。
int southCellIndex(int sign) {
    static const int map[12] = {1, 2, 3, 7, 11, 15, 14, 13, 12, 8, 4, 0};
    return map[((sign % 12) + 12) % 12];
}

// 十二宫的梵文名（BPHS 常用简写），截图中标注在格子外缘。
QString bhavaName(int house) {
    static const char* names[12] = {
        "Tanu", "Dhanu", "Sahaja", "Bandhu", "Putra", "Ari",
        "Yuvati", "Randhra", "Dharma", "Karma", "Labha", "Vyaya"};
    if (house < 1 || house > 12) return QString();
    return QString::fromLatin1(names[house - 1]);
}

// 宫多边形在水平线 y 处的左右边界。文字既按它的中点居中，
// 也拿它的宽度当可用宽度——角上的三角形很窄，不能按质心硬塞。
void horizontalSpan(const QPolygonF& poly, double y, double* x1, double* x2) {
    double low = 1e9, high = -1e9;
    for (int i = 0; i < poly.size(); ++i) {
        const QPointF& a = poly[i];
        const QPointF& b = poly[(i + 1) % poly.size()];
        if (std::abs(a.y() - b.y()) < 1e-12) {
            if (std::abs(a.y() - y) < 1e-9) {
                low = std::min(low, std::min(a.x(), b.x()));
                high = std::max(high, std::max(a.x(), b.x()));
            }
            continue;
        }
        const double t = (y - a.y()) / (b.y() - a.y());
        if (t < -1e-9 || t > 1.0 + 1e-9) continue;
        const double x = a.x() + t * (b.x() - a.x());
        low = std::min(low, x);
        high = std::max(high, x);
    }
    if (high <= low) {
        low = 0.5;
        high = 0.5;
    }
    *x1 = low;
    *x2 = high;
}

QPointF toWidget(const QPointF& relative, const QRectF& box) {
    return QPointF(box.left() + relative.x() * box.width(),
                   box.top() + relative.y() * box.height());
}

QPolygonF toWidget(const QPolygonF& relative, const QRectF& box) {
    QPolygonF out;
    out.reserve(relative.size());
    for (const QPointF& point : relative) out << toWidget(point, box);
    return out;
}

// 南印度盘 4×4 网格中第 (col,row) 格在控件中的矩形。
QRectF columnRect(int col, int row, const QRectF& box) {
    const double w = box.width() / 4.0, h = box.height() / 4.0;
    return QRectF(box.left() + col * w, box.top() + row * h, w, h);
}

int houseOfSign(int sign, int ascendantSign) {
    return ((sign - ascendantSign) % 12 + 12) % 12 + 1;
}

QColor natureStrong(ChartWidget::Nature nature) {
    switch (nature) {
        case ChartWidget::Nature::Benefic: return kBenefic;
        case ChartWidget::Nature::Malefic: return kMalefic;
        case ChartWidget::Nature::Neutral: return kNeutral;
    }
    return kNeutral;
}

QColor natureWash(ChartWidget::Nature nature) {
    switch (nature) {
        case ChartWidget::Nature::Benefic: return kBeneficWash;
        case ChartWidget::Nature::Malefic: return kMaleficWash;
        case ChartWidget::Nature::Neutral: return kNeutralWash;
    }
    return kNeutralWash;
}

// 环形盘用：文字框是否与已放好的文字框相撞（四周各留 1.5px 余量）。
bool overlapsPlaced(const std::vector<QRectF>& placed, const QRectF& rect) {
    for (const QRectF& other : placed) {
        if (rect.intersects(other.adjusted(-1.5, -1.5, 1.5, 1.5))) return true;
    }
    return false;
}

// 环形盘用：文字框四角是否都还在环带内（按到圆心的距离判断）。
bool insideBand(const QRectF& rect, const QPointF& center, double inner, double outer) {
    const QPointF corners[4] = {rect.topLeft(), rect.topRight(), rect.bottomLeft(),
                                rect.bottomRight()};
    for (const QPointF& corner : corners) {
        const double distance = std::hypot(corner.x() - center.x(), corner.y() - center.y());
        if (distance < inner - 0.5 || distance > outer + 0.5) return false;
    }
    return true;
}

}  // namespace

// 圆形盘的极坐标：0° 在正东（3 点钟），角度逆时针增长。
// 恒星黄经 0° = 白羊 0°，正好对上最东端，因此黄经可直接当角度用。
QPointF polarPoint(const QPointF& center, double radius, double degrees) {
    const double rad = degrees * 3.14159265358979323846 / 180.0;
    return QPointF(center.x() + radius * std::cos(rad),
                   center.y() - radius * std::sin(rad));
}

ChartWidget::ChartWidget(QWidget* parent) : QWidget(parent) {
    setMinimumSize(420, 460);
    setMouseTracking(true);
    setCursor(Qt::PointingHandCursor);
    // 控件本身不挂常驻提示：鼠标停在哪里都只弹「第 N 宫」这类就地提示，
    // 不再叠一段解释「格子里的数字是什么」的长文。
    setToolTip(QString());

    // 宫主星闪烁：60ms 一帧、每帧推进 0.2 弧度，一个呼吸约 1.9 秒。
    blinkTimer_ = new QTimer(this);
    blinkTimer_->setInterval(60);
    connect(blinkTimer_, &QTimer::timeout, this, [this] {
        blinkPhase_ += 0.20;
        if (blinkPhase_ > 6.283185307179586) blinkPhase_ -= 6.283185307179586;
        update();
    });
}

void ChartWidget::setStyle(Style style) {
    // 流年盘是圆形多环盘，与南北排盘样式无关，切换时忽略。
    if (transitMode_) return;
    if (style_ == style) return;
    style_ = style;
    placed_.clear();
    update();
}

void ChartWidget::refreshLanguage() {
    // 控件本身不带常驻提示，换语言时只需收起正在显示的那一条。
    QToolTip::hideText();
    update();
}

void ChartWidget::setChart(const jyotish::VargaChart& chart) {
    chart_ = chart;
    // 换盘后原来选中的行星可能不在了，清掉选择避免高亮错位。
    hasSelection_ = false;
    hasHouseSelection_ = false;
    selectedHouse_ = 0;
    if (blinkTimer_ != nullptr) blinkTimer_->stop();
    placed_.clear();
    hasHover_ = false;
    update();
}

void ChartWidget::setAscendantLongitude(double siderealLongitude) {
    ascendantLongitude_ = siderealLongitude;
    hasAscendant_ = true;
    update();
}

void ChartWidget::setSavScores(const std::array<int, 12>& sarvaByHouse) {
    savScores_ = sarvaByHouse;
    hasSavScores_ = true;
    update();
}

void ChartWidget::setTransitOverlay(const std::vector<jyotish::PlanetPosition>& positions) {
    transitPositions_ = positions;
    transitMode_ = true;
    placed_.clear();
    update();
}

void ChartWidget::setTransitCaption(const QString& caption) {
    transitCaption_ = caption;
    if (transitMode_) update();
}

void ChartWidget::clearTransitOverlay() {
    if (!transitMode_) return;
    transitMode_ = false;
    transitPositions_.clear();
    update();
}

void ChartWidget::setSelectedPlanet(jyotish::Planet planet, bool selected) {
    if (!hasSelection_ && !selected) return;
    hasSelection_ = selected;
    selected_ = planet;
    if (hasSelection_) clearHouseSelection();
    update();
}

void ChartWidget::clearSelection() {
    if (!hasSelection_) return;
    hasSelection_ = false;
    update();
}

jyotish::Planet ChartWidget::houseLord(int house) const {
    if (house < 1 || house > 12) return jyotish::Planet::Ascendant;
    const int sign = ((chart_.ascendantSign + house - 1) % 12 + 12) % 12;
    return signLord(sign);
}

int ChartWidget::signNumberOfHouse(int house) const {
    if (house < 1 || house > 12) return 0;
    // 星座编号从白羊 = 1 起，与纸质盘、Parashara's Light 的写法一致。
    return ((chart_.ascendantSign + house - 1) % 12 + 12) % 12 + 1;
}

ChartWidget::Nature ChartWidget::lordDignity(int house) const {
    const jyotish::Planet lord = houseLord(house);
    // 罗睺、计都不主星座，走到这里就说明这一宫没有可判的宫主星。
    if (lord == jyotish::Planet::Ascendant) return Nature::Neutral;

    int sign = -1;
    for (const auto& position : chart_.planets) {
        if (position.planet != lord) continue;
        sign = position.sign;
        break;
    }
    if (sign < 0) return Nature::Neutral;

    if (ownsSign(lord, sign)) return Nature::Benefic;  // 入庙
    const int exalt = exaltationSign(lord);
    if (exalt >= 0) {
        if (sign == exalt) return Nature::Benefic;               // 擢升
        if (sign == (exalt + 6) % 12) return Nature::Malefic;    // 入弱（落陷）
    }
    return Nature::Neutral;
}

void ChartWidget::setSelectedHouse(int house, bool selected) {
    if (selected && (house < 1 || house > 12)) return;
    const bool changed =
        (hasHouseSelection_ != selected) || (selected && selectedHouse_ != house);
    if (!changed) return;

    hasHouseSelection_ = selected;
    selectedHouse_ = selected ? house : 0;

    // 选中行星和选中宫位是两套配色，同时开着会打架，这里互斥。
    if (hasHouseSelection_ && hasSelection_) {
        hasSelection_ = false;
        emit planetPicked(selected_, false);
    }

    if (hasHouseSelection_) {
        blinkPhase_ = 0.0;
        if (blinkTimer_ != nullptr) blinkTimer_->start();
    } else if (blinkTimer_ != nullptr) {
        blinkTimer_->stop();
    }
    update();
}

void ChartWidget::clearHouseSelection() {
    if (!hasHouseSelection_) return;
    hasHouseSelection_ = false;
    selectedHouse_ = 0;
    if (blinkTimer_ != nullptr) blinkTimer_->stop();
    update();
}

QRectF ChartWidget::houseNumberRect(int house) const {
    if (house < 1 || house > 12) return QRectF();
    return numberRects_[house - 1];
}


ChartWidget::Nature ChartWidget::natureOf(jyotish::Planet planet) {
    switch (planet) {
        case jyotish::Planet::Jupiter:
        case jyotish::Planet::Venus:
        case jyotish::Planet::Moon:
            return Nature::Benefic;
        case jyotish::Planet::Mercury:
            return Nature::Neutral;
        case jyotish::Planet::Sun:
        case jyotish::Planet::Mars:
        case jyotish::Planet::Saturn:
        case jyotish::Planet::Rahu:
        case jyotish::Planet::Ketu:
        case jyotish::Planet::Ascendant:
            return Nature::Malefic;
    }
    return Nature::Neutral;
}

std::vector<int> ChartWidget::drishtiOffsets(jyotish::Planet planet) {
    // 整宫制：所有行星都相位第 7 宫；火星加 4/8，木星加 5/9，土星加 3/10。
    // 罗睺、计都按常见的 5/9 处理（此点各家不一，注释在此备查）。
    switch (planet) {
        case jyotish::Planet::Mars: return {4, 7, 8};
        case jyotish::Planet::Jupiter: return {5, 7, 9};
        case jyotish::Planet::Saturn: return {3, 7, 10};
        case jyotish::Planet::Rahu:
        case jyotish::Planet::Ketu: return {5, 7, 9};
        default: return {7};
    }
}

std::vector<int> ChartWidget::highlightedHouses() const {
    std::vector<int> houses;
    if (!hasSelection_ || chart_.planets.empty()) return houses;

    // 找到被选中行星所在的宫。
    int sourceHouse = 0;
    for (const auto& position : chart_.planets) {
        if (position.planet != selected_) continue;
        sourceHouse = houseOfSign(position.sign, chart_.ascendantSign);
        break;
    }
    if (sourceHouse == 0) return houses;

    for (int offset : drishtiOffsets(selected_)) {
        const int house = (sourceHouse - 1 + offset - 1) % 12 + 1;
        houses.push_back(house);
    }
    std::sort(houses.begin(), houses.end());
    houses.erase(std::unique(houses.begin(), houses.end()), houses.end());
    return houses;
}

QRectF ChartWidget::planetHitRect(jyotish::Planet planet) const {
    for (const Placed& item : placed_) {
        if (item.planet == planet) return item.rect;
    }
    return QRectF();
}

QRect ChartWidget::paperRect() const {
    // 流年盘是圆形，打印取景取一个正方形区域。
    if (transitMode_) {
        const CircularLayout geo = circularLayout();
        if (geo.outer < 90.0) return QRect();
        return QRect(static_cast<int>(std::round(geo.center.x() - geo.outer)),
                     static_cast<int>(std::round(geo.center.y() - geo.outer)),
                     static_cast<int>(std::round(geo.outer * 2.0)),
                     static_cast<int>(std::round(geo.outer * 2.0)));
    }
    const QRectF target = chartBoxRect(nullptr);
    if (target.isNull()) return QRect();
    return QRect(static_cast<int>(std::round(target.left())),
                 static_cast<int>(std::round(target.top())),
                 static_cast<int>(std::round(target.width())),
                 static_cast<int>(std::round(target.height())));
}

// 北方 / 南方盘共用的盘面矩形。
// 北方盘高度不变、宽度放大到 1.5 倍，成了横向矩形；
// 南方盘直接取同一高度，只在宽度有余量时向右铺到 2.82 : 1，
// 这样两种排盘的视觉高度一致，切换时不会一个高一个矮。
QRectF ChartWidget::chartBoxRect(double* side) const {
    if (side != nullptr) *side = 0.0;
    const double margin = 8.0;
    const double availW = width() - 2.0 * margin;
    const double availH = height() - kChartTitleHeight - 2.0 * margin;

    // 南印度盘左右要留标注带（宫位名与分数竖排写在盘面外）。
    const bool south = (style_ == Style::SouthIndian);
    const double labelX = south ? 42.0 : 0.0;
    const double drawW = availW - 2.0 * labelX;

    // 高度按北方盘的 1.5 : 1 反推：左右栏不够宽时才会略微压矮，
    // 一旦窗口够宽，高度就是可用高度的整份，与原来一致。
    // 上下各留 26px：南方盘要在盘面外写「宫位名 分数」，北方盘也留同样的
    // 空档，两种排盘的高度才会完全一致。
    constexpr double kVerticalReserve = 26.0;
    double h = std::min(availH - 2.0 * kVerticalReserve, availW / 1.5);
    if (h < 90.0) return QRectF();
    const double w = south ? std::min(drawW, h * 2.82) : h * 1.5;
    if (w < 150.0) return QRectF();

    // 两个方向都按整幅宽高居中，南北两盘的上沿、下沿因此对齐。
    const QRectF box(margin + labelX + (drawW - w) / 2.0,
                     kChartTitleHeight + margin + (availH - h) / 2.0, w, h);
    if (side != nullptr) *side = std::min(box.width(), box.height());
    return box;
}

void ChartWidget::mousePressEvent(QMouseEvent* event) {
    if (event->button() != Qt::LeftButton) {
        QWidget::mousePressEvent(event);
        return;
    }

    // 宫位数字先判：它贴在宫角，和行星文字不重叠，但判断成本极低。
    for (int house = 1; house <= 12; ++house) {
        if (!numberRects_[house - 1].contains(event->position())) continue;
        const bool sameOne = hasHouseSelection_ && selectedHouse_ == house;
        setSelectedHouse(house, !sameOne);
        emit housePicked(house, !sameOne);
        return;
    }

    int hit = -1;
    for (std::size_t i = 0; i < placed_.size(); ++i) {
        if (placed_[i].rect.contains(event->position())) {
            hit = static_cast<int>(i);
            break;
        }
    }

    if (hit < 0) {
        // 点空白：两套选中都取消。
        const int previousHouse = selectedHouse_;
        bool hadHouse = hasHouseSelection_;
        bool changed = false;
        if (hasSelection_) {
            hasSelection_ = false;
            emit planetPicked(selected_, false);
            changed = true;
        }
        if (hadHouse) {
            clearHouseSelection();
            emit housePicked(previousHouse, false);
            changed = true;
        }
        if (changed) update();
        return;
    }

    const jyotish::Planet planet = placed_[hit].planet;
    if (hasSelection_ && selected_ == planet) {
        hasSelection_ = false;
        update();
        emit planetPicked(planet, false);
        return;
    }
    // 选中行星时收起宫位高亮，免得两套颜色混在一起。
    if (hasHouseSelection_) {
        const int previousHouse = selectedHouse_;
        clearHouseSelection();
        emit housePicked(previousHouse, false);
    }
    hasSelection_ = true;
    selected_ = planet;
    update();
    emit planetPicked(planet, true);
}

void ChartWidget::mouseMoveEvent(QMouseEvent* event) {
    // 宫位数字悬浮：只报宫位名，不带星座、也不带「数字是什么」的解释。
    for (int house = 1; house <= 12; ++house) {
        const QRectF rect = numberRects_[house - 1];
        if (!rect.contains(event->position())) continue;
        const QString text = I18n::tr(QStringLiteral("第 %1 宫 · %2 座"))
                                 .arg(house)
                                 .arg(signNameLocal(signNumberOfHouse(house) - 1));
        QToolTip::showText(event->globalPosition().toPoint(), text, this,
                           rect.toAlignedRect(), 4000);
        break;
    }
    bool found = false;
    jyotish::Planet planet = jyotish::Planet::Sun;
    for (const Placed& item : placed_) {
        if (item.rect.contains(event->position())) {
            found = true;
            planet = item.planet;
            break;
        }
    }
    if (found != hasHover_ || (found && planet != hoveredPlanet_)) {
        hasHover_ = found;
        hoveredPlanet_ = planet;
        update();
    }
    QWidget::mouseMoveEvent(event);
}

void ChartWidget::leaveEvent(QEvent* event) {
    QToolTip::hideText();
    if (hasHover_) {
        hasHover_ = false;
        update();
    }
    QWidget::leaveEvent(event);
}

void ChartWidget::contextMenuEvent(QContextMenuEvent* event) {
    // 宫位数字上保留原有的点选交互，不弹菜单。
    for (int house = 1; house <= 12; ++house) {
        if (numberRects_[house - 1].contains(event->pos())) return;
    }
    // 行星上右键：弹出「以此行星作为上升排盘」菜单。
    for (const Placed& item : placed_) {
        if (!item.rect.contains(event->pos())) continue;
        if (item.planet == jyotish::Planet::Ascendant) {
            // 上升点本身作为上升没有意义，落回空白菜单。
            break;
        }
        emit planetContextMenu(item.planet, event->globalPos());
        return;
    }
    emit blankContextMenu(event->globalPos());
}

void ChartWidget::paintEvent(QPaintEvent* event) {
    QWidget::paintEvent(event);

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setRenderHint(QPainter::TextAntialiasing, true);

    // 整个控件与星盘共用同一张天空蓝砂粒纹理，背景不再出现灰白分界。
    painter.fillRect(rect(), Theme::backgroundBrush());

    // 先把盘面几何算出来：标题要落在「控件顶边 → 盘面上沿」这段空白带的
    // 垂直正中，顶部留白越高标题越往下走，不再贴着资料条。
    double side = 0.0;
    const QRectF box = transitMode_ ? QRectF() : chartBoxRect(&side);
    double blankBottom = kChartTitleHeight;
    if (transitMode_) {
        const CircularLayout geo = circularLayout();
        if (geo.outer >= 90.0) blankBottom = geo.center.y() - geo.outer;
    } else if (!box.isNull()) {
        // 南方盘在盘面上沿之外还有一行「宫位名 分数」标注，标题要让开这 24px。
        blankBottom = box.top() - (style_ == Style::SouthIndian ? 24.0 : 0.0);
    }
    blankBottom = std::max(blankBottom, kChartTitleHeight);

    // 盘面标题放大并居中：字号跟着盘面宽度走，窄盘也不会溢出。
    QFont titleFont = font();
    titleFont.setBold(true);
    titleFont.setPointSizeF(std::clamp(width() / 62.0, 13.0, 24.0));
    painter.setFont(titleFont);
    painter.setPen(kInk);
    const QRectF titleRect(0.0, 0.0, width(), blankBottom);
    if (transitMode_) {
        painter.drawText(titleRect, Qt::AlignCenter,
                         I18n::tr(QStringLiteral("内：本命盘　外：流年盘（Gochara）")));
        drawCircularChart(painter);
        return;
    }
    const QString title = QString("D%1  %2").arg(chart_.division).arg(
        QString::fromStdString(jyotish::VargaCalculator::divisionName(chart_.division)));
    painter.drawText(titleRect, Qt::AlignCenter, title);

    // 盘面尺寸统一由 chartBoxRect() 计算：北方盘 1.5 : 1 横向矩形，
    // 南方盘与之等高；标注带的留白也在里面算好。
    if (box.isNull()) return;

    // 盘面与窗口背景同色，只加一层极淡的提亮让边框以内更干净。
    painter.setPen(Qt::NoPen);
    painter.setBrush(Theme::backgroundBrush());
    painter.drawRect(box);
    painter.setBrush(QColor(244, 251, 255, 50));
    painter.drawRect(box);
    painter.setBrush(Qt::NoBrush);

    auto activeCell = [this](int house) -> const Cell& {
        if (style_ == Style::SouthIndian) {
            const int sign = (chart_.ascendantSign + house - 1) % 12;
            return southCells()[southCellIndex(sign)];
        }
        return cells()[house - 1];
    };

    // 选中行星 → 被相位宫位与行星的着色方案
    std::vector<int> highlighted;
    Nature nature = Nature::Neutral;
    if (hasSelection_) {
        highlighted = highlightedHouses();
        nature = natureOf(selected_);
    }

    // 选中宫位 → 该宫宫主星的强弱与闪烁透明度（0.34 暗 ~ 1.0 亮）。
    Nature lordNature = Nature::Neutral;
    jyotish::Planet lordPlanet = jyotish::Planet::Ascendant;
    double lordAlpha = 1.0;
    if (hasHouseSelection_) {
        lordNature = lordDignity(selectedHouse_);
        lordPlanet = houseLord(selectedHouse_);
        lordAlpha = 0.34 + 0.66 * 0.5 * (1.0 - std::cos(blinkPhase_));
    }

    // 宫底色：被相位且宫内没有行星时铺一层浅色
    if (hasSelection_ && !highlighted.empty()) {
        painter.setPen(Qt::NoPen);
        painter.setBrush(natureWash(nature));
        for (int house : highlighted) {
            const QPolygonF polygon = toWidget(activeCell(house).poly, box);
            bool occupied = false;
            const int sign = (chart_.ascendantSign + house - 1) % 12;
            for (const auto& position : chart_.planets) {
                if (position.planet == jyotish::Planet::Ascendant) continue;
                if (position.sign == sign) {
                    occupied = true;
                    break;
                }
            }
            if (!occupied) painter.drawPolygon(polygon);
        }
        painter.setBrush(Qt::NoBrush);
    }

    // 选中的宫：按宫主星强弱铺一层浅色，指出「点的是这一宫」。
    if (hasHouseSelection_) {
        painter.setPen(Qt::NoPen);
        painter.setBrush(natureWash(lordNature));
        painter.drawPolygon(toWidget(activeCell(selectedHouse_).poly, box));
        painter.setBrush(Qt::NoBrush);
    }

    // 网格
    QPen linePen(kLine, std::max(1.0, side / 520.0));
    painter.setPen(linePen);
    painter.drawRect(box);
    if (style_ == Style::SouthIndian) {
        // 南印度盘：外圈 12 格由 3 横 3 竖切出，中央 2×2 合并留空（不写 Lagna）。
        // 参考盘：顶行 4 格、右列 3 格、底行 4 格、左列 3 格，中央空白。
        const QPointF lines[3] = {QPointF(0.25, 0), QPointF(0.5, 0), QPointF(0.75, 0)};
        for (int i = 0; i < 3; ++i) {
            const double p = (i + 1) / 4.0;
            // 竖线：第 2 条（x=0.5）只画在上下两段，避开中央空白。
            if (i != 1) {
                painter.drawLine(toWidget(QPointF(p, 0.0), box), toWidget(QPointF(p, 1.0), box));
            } else {
                painter.drawLine(toWidget(QPointF(p, 0.0), box), toWidget(QPointF(p, 0.25), box));
                painter.drawLine(toWidget(QPointF(p, 0.75), box), toWidget(QPointF(p, 1.0), box));
            }
            // 横线：第 2 条（y=0.5）只画在左右两段，避开中央空白。
            if (i != 1) {
                painter.drawLine(toWidget(QPointF(0.0, p), box), toWidget(QPointF(1.0, p), box));
            } else {
                painter.drawLine(toWidget(QPointF(0.0, p), box), toWidget(QPointF(0.25, p), box));
                painter.drawLine(toWidget(QPointF(0.75, p), box), toWidget(QPointF(1.0, p), box));
            }
        }

        // 外缘标注：12 宫的「梵文名 + SAV 分数」。
        // 顶行写在格子上方、底行写在格子下方，左右列文字竖排。
        // 流年模式下外圈已有标题，内盘不再画外缘标注以免重叠。
        QFont bhavaFont = font();
        bhavaFont.setPointSizeF(std::max(7.0, box.width() / 96.0));
        painter.setFont(bhavaFont);
        const QFontMetricsF bhavaMetrics(bhavaFont);
        for (int house = 1; house <= 12; ++house) {
            if (transitMode_) break;
            const int sign = (chart_.ascendantSign + house - 1) % 12;
            const int cellIndex = southCellIndex(sign);
            const int row = cellIndex / 4, col = cellIndex % 4;
            QString text = bhavaName(house);
            if (hasSavScores_) text += QString(" %1").arg(savScores_[house - 1]);

            const QRectF cell(columnRect(col, row, box));
            if (row == 0) {
                // 顶行：文字在格子上方，水平居中。
                const double w = bhavaMetrics.horizontalAdvance(text);
                painter.setPen(kInk);
                painter.drawText(QRectF(cell.center().x() - w / 2.0, box.top() - 22.0,
                                        w, 20.0), Qt::AlignCenter, text);
            } else if (row == 3) {
                // 底行：文字在格子下方，水平居中。
                const double w = bhavaMetrics.horizontalAdvance(text);
                painter.setPen(kInk);
                painter.drawText(QRectF(cell.center().x() - w / 2.0, box.bottom() + 2.0,
                                        w, 20.0), Qt::AlignCenter, text);
            } else if (col == 0) {
                // 左列：文字竖排（从上往下读），在格子左侧。
                painter.save();
                painter.translate(box.left() - 20.0, cell.center().y());
                painter.rotate(-90);
                const double w = bhavaMetrics.horizontalAdvance(text);
                painter.setPen(kInk);
                painter.drawText(QRectF(-w / 2.0, -8.0, w, 16.0), Qt::AlignCenter, text);
                painter.restore();
            } else {
                // 右列：文字竖排，在格子右侧。
                painter.save();
                painter.translate(box.right() + 20.0, cell.center().y());
                painter.rotate(-90);
                const double w = bhavaMetrics.horizontalAdvance(text);
                painter.setPen(kInk);
                painter.drawText(QRectF(-w / 2.0, -8.0, w, 16.0), Qt::AlignCenter, text);
                painter.restore();
            }
        }
        painter.setPen(linePen);
    } else {
        QPolygonF diamond;
        diamond << toWidget(QPointF(0.5, 0.0), box) << toWidget(QPointF(1.0, 0.5), box)
                << toWidget(QPointF(0.5, 1.0), box) << toWidget(QPointF(0.0, 0.5), box);
        painter.drawPolygon(diamond);
        painter.drawLine(toWidget(QPointF(0.0, 0.0), box), toWidget(QPointF(1.0, 1.0), box));
        painter.drawLine(toWidget(QPointF(1.0, 0.0), box), toWidget(QPointF(0.0, 1.0), box));
    }

    // 宫位命中区。北印度盘在宫角写「星座编号」；南印度盘照参考图不在格内写数字，
    // 只把外缘的「宫位名 + 分数」作为命中区，悬浮仍提示第 N 宫 · 星座。
    QFont numberFont = font();
    numberFont.setBold(true);
    numberFont.setPointSizeF(std::max(6.0, side / 58.0));
    painter.setFont(numberFont);
    const QFontMetricsF numberMetrics(numberFont);
    for (int house = 1; house <= 12; ++house) {
        const int sign = (chart_.ascendantSign + house - 1) % 12;
        if (style_ == Style::SouthIndian) {
            const int cellIndex = southCellIndex(sign);
            const int row = cellIndex / 4, col = cellIndex % 4;
            const QRectF cell(columnRect(col, row, box));
            if (row == 0) {
                numberRects_[house - 1] =
                    QRectF(cell.left(), box.top() - 24.0, cell.width(), 24.0);
            } else if (row == 3) {
                numberRects_[house - 1] =
                    QRectF(cell.left(), box.bottom(), cell.width(), 24.0);
            } else if (col == 0) {
                numberRects_[house - 1] =
                    QRectF(box.left() - 32.0, cell.top(), 32.0, cell.height());
            } else {
                numberRects_[house - 1] =
                    QRectF(box.right(), cell.top(), 32.0, cell.height());
            }
            continue;
        }

        const QPointF anchor = toWidget(activeCell(house).numberAnchor, box);
        const QString text = QString::number(signNumberOfHouse(house));
        const QRectF tight = numberMetrics.boundingRect(text);
        const QRectF textRect(anchor.x() - tight.width() / 2.0,
                              anchor.y() - tight.height() / 2.0,
                              tight.width(), tight.height());
        numberRects_[house - 1] = textRect.adjusted(-5, -4, 5, 4);

        const bool lit = std::find(highlighted.begin(), highlighted.end(), house) !=
                         highlighted.end();
        const bool picked = hasHouseSelection_ && selectedHouse_ == house;
        painter.setPen(picked ? natureStrong(lordNature) : (lit ? natureStrong(nature) : kNumber));
        painter.drawText(textRect, Qt::AlignCenter, text);
    }

    // 行星
    placed_.clear();
    // 行星缩写字号放大到原来的 1.5 倍（用户要求一眼能看清），
    // 度数/宿名只放大 1.2 倍，免得一行太长把宫格撑爆。
    const bool showDetail = chart_.division == 1;
    const double baseAbbr = std::max(9.5, side / 37.0);
    const double baseDetail = std::max(6.0, side / 62.0);

    for (int house = 1; house <= 12; ++house) {
        const int sign = (chart_.ascendantSign + house - 1) % 12;

        struct Entry {
            jyotish::Planet planet;
            QString abbr;
            QString detail;
            QColor ink;
            bool clickable = true;
        };
        std::vector<Entry> entries;

        // 上升不是行星，planets 里没有它；但第一宫要标 As（参考盘面的写法）。
        if (house == 1 && hasAscendant_) {
            Entry entry;
            entry.planet = jyotish::Planet::Ascendant;
            entry.abbr = "As";
            entry.ink = planetInk(jyotish::Planet::Ascendant);
            entry.clickable = false;
            if (showDetail) {
                const int degrees = static_cast<int>(std::floor(
                    ascendantLongitude_ - std::floor(ascendantLongitude_ / 30.0) * 30.0));
                const double within = ascendantLongitude_ - std::floor(ascendantLongitude_ / 30.0) * 30.0;
                const int minutes =
                    static_cast<int>(std::floor((within - degrees) * 60.0));
                const int index = jyotish::Nakshatra::indexOf(ascendantLongitude_);
                entry.detail = QString("%1:%2 %3")
                                   .arg(degrees, 2, 10, QChar('0'))
                                   .arg(minutes, 2, 10, QChar('0'))
                                   .arg(nakshatraAbbreviation(
                                       jyotish::Nakshatra::info(index).sanskrit));
            }
            entries.push_back(entry);
        }

        for (const auto& position : chart_.planets) {
            if (position.sign != sign) continue;

            Entry entry;
            entry.planet = position.planet;
            entry.abbr = planetAbbreviation(position.planet) + (position.retrograde ? "R" : "");
            entry.ink = planetInk(position.planet);
            if (showDetail) {
                // D1 才写「度:分 宿缩写」；分盘的度数无意义，只留缩写。
                const int degrees = static_cast<int>(std::floor(position.degreesInSign));
                const int minutes =
                    static_cast<int>(std::floor((position.degreesInSign - degrees) * 60.0));
                const int index = jyotish::Nakshatra::indexOf(position.siderealLongitude);
                entry.detail = QString("%1:%2 %3")
                                   .arg(degrees, 2, 10, QChar('0'))
                                   .arg(minutes, 2, 10, QChar('0'))
                                   .arg(nakshatraAbbreviation(
                                       jyotish::Nakshatra::info(index).sanskrit));
            }
            entries.push_back(entry);
        }
        if (entries.empty()) continue;

        // 宫格宽度：取文字块上沿、中线、下沿三处跨度的最小值。
        // 角上的三角形在顶点处最宽、越往外越窄，只按中线算会溢出。
        const QPolygonF poly = activeCell(house).poly;
        const double centroidY = activeCell(house).centroid.y();

        double scale = 1.0;
        if (entries.size() >= 2) scale = 0.95;
        if (entries.size() >= 3) scale = 0.90;
        if (entries.size() >= 5) scale = 0.82;
        if (entries.size() >= 7) scale = 0.74;

        QFont abbrFont = font();
        abbrFont.setBold(true);
        QFont detailFont = font();

        auto measure = [&](double factor, double* widestOut, double* lineHeightOut) {
            abbrFont.setPointSizeF(baseAbbr * factor);
            detailFont.setPointSizeF(baseDetail * factor);
            const QFontMetricsF abbrMetrics(abbrFont);
            const QFontMetricsF detailMetrics(detailFont);
            const double gap = 3.5 * factor;
            double widest = 0.0;
            for (const Entry& entry : entries) {
                const double detailWidth =
                    entry.detail.isEmpty() ? 0.0 : gap + detailMetrics.horizontalAdvance(entry.detail);
                widest = std::max(widest,
                                  abbrMetrics.horizontalAdvance(entry.abbr) + detailWidth);
            }
            *widestOut = widest;
            *lineHeightOut = std::max(abbrMetrics.height(), detailMetrics.height());
        };

        double widest = 0.0, lineHeight = 0.0;
        for (int attempt = 0; attempt < 4; ++attempt) {
            measure(scale, &widest, &lineHeight);
            const double halfBlock = lineHeight * entries.size() * 0.5 + 2.0;
            double narrowest = 1e9;
            for (double offset : {-0.9, 0.0, 0.9}) {
                const double y = std::clamp(centroidY + offset * halfBlock / box.height(),
                                            0.02, 0.98);
                double left = 0.0, right = 1.0;
                horizontalSpan(poly, y, &left, &right);
                narrowest = std::min(narrowest, (right - left) * box.width());
            }
            const double available = std::max(20.0, narrowest - 6.0);
            if (widest <= available) break;
            scale = std::max(0.30, scale * available / widest);
        }

        // 最终的水平中心按块中线处的跨度取中点，再朝「远离内角数字」的方向让开一点，
        // 最后把整块夹回宫格内——放大字号后角上的窄宫很容易让文字探出宫界。
        double spanLeft = 0.0, spanRight = 1.0;
        horizontalSpan(poly, centroidY, &spanLeft, &spanRight);
        const double spanLeftPx = box.left() + spanLeft * box.width();
        const double spanRightPx = box.left() + spanRight * box.width();
        const QPointF anchor = toWidget(activeCell(house).centroid, box);
        double centerFraction = (spanLeft + spanRight) * 0.5;
        const double numberX = activeCell(house).numberAnchor.x();
        const double push = 0.034;
        if (centerFraction > numberX + 1e-6) {
            centerFraction = std::min(spanRight - 0.01, centerFraction + push);
        } else if (centerFraction < numberX - 1e-6) {
            centerFraction = std::max(spanLeft + 0.01, centerFraction - push);
        }
        double centerX = box.left() + centerFraction * box.width();
        if (widest + 4.0 <= spanRightPx - spanLeftPx) {
            centerX = std::clamp(centerX, spanLeftPx + widest / 2.0 + 2.0,
                                 spanRightPx - widest / 2.0 - 2.0);
        } else {
            centerX = (spanLeftPx + spanRightPx) / 2.0;
        }

        const QFontMetricsF abbrMetrics(abbrFont);
        const QFontMetricsF detailMetrics(detailFont);
        const double gap = 3.5 * scale;

        double y = anchor.y() - lineHeight * entries.size() / 2.0;
        const double startX = centerX - widest / 2.0;

        for (const Entry& entry : entries) {
            const bool isSelected = hasSelection_ && selected_ == entry.planet;
            const bool lit = entry.clickable && hasSelection_ &&
                             std::find(highlighted.begin(), highlighted.end(), house) !=
                                 highlighted.end();
            // 宫主星：按庙旺入弱着色，并随计时器呼吸式明暗变化。
            const bool isLord = entry.clickable &&
                                lordPlanet != jyotish::Planet::Ascendant &&
                                entry.planet == lordPlanet;
            QColor ink = entry.ink;
            if (isLord) {
                ink = natureStrong(lordNature);
                ink.setAlphaF(std::clamp(lordAlpha, 0.0, 1.0));
            } else if (lit) {
                ink = natureStrong(nature);
            }

            const double abbrWidth = abbrMetrics.horizontalAdvance(entry.abbr);
            const double detailWidth =
                entry.detail.isEmpty() ? 0.0 : detailMetrics.horizontalAdvance(entry.detail);
            const QRectF rowRect(startX - 2, y, widest + 4, lineHeight);

            if (isSelected) {
                painter.setPen(QPen(kPickGold, 1.6));
                painter.setBrush(QColor(255, 246, 214, 200));
                painter.drawRoundedRect(rowRect.adjusted(-2, -1, 2, 1), 4, 4);
                painter.setBrush(Qt::NoBrush);
            } else if (isLord) {
                // 宫主星的行垫一层随呼吸变化的同色晕，太阳、火星本身就近红，
                // 只换字色看不出来，加这层才看得出在闪。
                const double pulse = std::clamp((lordAlpha - 0.34) / 0.66, 0.0, 1.0);
                QColor halo = natureStrong(lordNature);
                halo.setAlphaF(0.10 + 0.24 * pulse);
                painter.setPen(Qt::NoPen);
                painter.setBrush(halo);
                painter.drawRoundedRect(rowRect.adjusted(-2, -1, 2, 1), 4, 4);
                painter.setBrush(Qt::NoBrush);
            } else if (hasHover_ && hoveredPlanet_ == entry.planet) {
                painter.setPen(Qt::NoPen);
                painter.setBrush(QColor(0, 0, 0, 14));
                painter.drawRoundedRect(rowRect.adjusted(-2, -1, 2, 1), 4, 4);
                painter.setBrush(Qt::NoBrush);
            }

            painter.setFont(abbrFont);
            painter.setPen(ink);
            painter.drawText(QRectF(startX, y, abbrWidth + 2, lineHeight),
                             Qt::AlignLeft | Qt::AlignVCenter, entry.abbr);

            if (!entry.detail.isEmpty()) {
                painter.setFont(detailFont);
                painter.setPen(isLord ? ink : (lit ? natureStrong(nature) : QColor(108, 96, 82)));
                painter.drawText(QRectF(startX + abbrWidth + gap, y, detailWidth + 2, lineHeight),
                                 Qt::AlignLeft | Qt::AlignVCenter, entry.detail);
            }

        placed_.push_back({entry.planet, rowRect});
            y += lineHeight;
        }
    }

}

// ─────────────────────────────────────────────────────────────────────────────
// 圆形流年盘：内圈本命盘、外圈流年盘（Gochara），替代原来的方格外圈。
// 版式参照纸质盘：最外一圈是星座编号（1 = 白羊在正东，逆时针），
// 中间两圈分别放流年行星与本命行星，圆心写起盘时刻与大运链。
// ─────────────────────────────────────────────────────────────────────────────

ChartWidget::CircularLayout ChartWidget::circularLayout() const {
    CircularLayout layout;
    const double margin = 12.0;
    const double topOffset = kChartTitleHeight;  // 顶部标题占位
    const double availW = width() - 2.0 * margin;
    const double availH = height() - topOffset - 2.0 * margin;
    const double side = std::min(availW, availH);
    if (side < 180.0) return layout;

    layout.center = QPointF(width() / 2.0, topOffset + margin + availH / 2.0);
    layout.outer = side / 2.0;
    layout.numberRadius = layout.outer * 0.930;   // 编号带（流年环之外）
    layout.transitOuter = layout.outer * 0.855;   // 流年环
    layout.transitInner = layout.outer * 0.628;
    layout.natalOuter = layout.outer * 0.600;     // 本命环（与流年环之间留一道细缝）
    layout.natalInner = layout.outer * 0.370;     // 中心圆
    return layout;
}

void ChartWidget::drawCircularChart(QPainter& painter) {
    const CircularLayout geo = circularLayout();
    if (geo.outer < 90.0) return;

    const QPointF c = geo.center;
    const double R = geo.outer;
    placed_.clear();
    for (QRectF& rect : numberRects_) rect = QRectF();

    painter.save();
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setRenderHint(QPainter::TextAntialiasing, true);

    // 圆盘底色与窗口同一张砂粒纹理，只提亮一点点让圆内更干净。
    QPainterPath disc;
    disc.addEllipse(c, R, R);
    painter.setPen(Qt::NoPen);
    painter.setBrush(Theme::backgroundBrush());
    painter.drawPath(disc);
    painter.setBrush(QColor(247, 252, 255, 70));
    painter.drawPath(disc);
    painter.setBrush(Qt::NoBrush);

    // 同心圆：外圆 / 流年环外缘 / 本命环外缘 / 中心圆。
    const QPen linePen(kLine, std::max(1.0, R / 240.0));
    painter.setPen(linePen);
    painter.drawEllipse(c, R, R);
    painter.drawEllipse(c, geo.transitOuter, geo.transitOuter);
    painter.drawEllipse(c, geo.transitInner, geo.transitInner);
    painter.drawEllipse(c, geo.natalOuter, geo.natalOuter);
    painter.drawEllipse(c, geo.natalInner, geo.natalInner);

    // 12 星座分界辐线：从中心圆拉到流年环外缘，编号留在最外圈带里。
    for (int k = 0; k < 12; ++k) {
        const double deg = k * 30.0;
        painter.drawLine(polarPoint(c, geo.natalInner, deg),
                         polarPoint(c, geo.transitOuter, deg));
    }

    // 度数细刻度：本命环外缘每 5° 一格，整 10° 略长。
    for (int deg = 0; deg < 360; deg += 5) {
        if (deg % 30 == 0) continue;
        const double len = (deg % 10 == 0) ? R * 0.018 : R * 0.010;
        painter.drawLine(polarPoint(c, geo.natalOuter, deg),
                         polarPoint(c, geo.natalOuter - len, deg));
    }

    // 星座编号：1 = 白羊在正东，编号压在 30° 分界线上（与参考盘一致）。
    QFont numberFont = font();
    numberFont.setBold(true);
    numberFont.setPointSizeF(std::max(8.0, R / 22.0));
    const QFontMetricsF numberMetrics(numberFont);
    painter.setFont(numberFont);
    const double numberW = numberMetrics.horizontalAdvance("12") + 6.0;
    const double numberH = numberMetrics.height();
    for (int k = 0; k < 12; ++k) {
        const QPointF p = polarPoint(c, geo.numberRadius, k * 30.0);
        const QRectF rect(p.x() - numberW / 2.0, p.y() - numberH / 2.0, numberW, numberH);
        const int house = ((k - chart_.ascendantSign) % 12 + 12) % 12 + 1;
        const bool picked = hasHouseSelection_ && selectedHouse_ == house;
        painter.setPen(picked ? kPickGold : kNumber);
        painter.drawText(rect, Qt::AlignCenter, QString::number(k + 1));
        // 悬停提示按「宫位」走：星座 k 对应该宫。
        numberRects_[house - 1] = rect.adjusted(-4, -2, 4, 2);
    }

    // 本命环
    std::vector<RingPlanet> natal;
    if (hasAscendant_) {
        natal.push_back({jyotish::Planet::Ascendant, ascendantLongitude_, false});
    }
    for (const auto& position : chart_.planets) {
        if (position.planet == jyotish::Planet::Ascendant) continue;
        natal.push_back({position.planet, position.siderealLongitude, position.retrograde});
    }
    // 流年环
    std::vector<RingPlanet> gochara;
    for (const auto& position : transitPositions_) {
        if (position.planet == jyotish::Planet::Ascendant) continue;
        gochara.push_back({position.planet, position.siderealLongitude, position.retrograde});
    }

    // 半径取环带正中，上下留白对称，文字才不会被外缘线挤着。
    drawCircularRing(painter, geo, natal,
                     (geo.natalInner + geo.natalOuter) * 0.5,
                     geo.natalOuter - geo.natalInner);
    drawCircularRing(painter, geo, gochara,
                     (geo.transitInner + geo.transitOuter) * 0.5,
                     geo.transitOuter - geo.transitInner);

    // 圆心：起盘时刻与大运链。
    if (!transitCaption_.isEmpty()) {
        QFont centerFont = font();
        centerFont.setPointSizeF(std::max(8.5, R / 20.0));
        painter.setFont(centerFont);
        painter.setPen(kInk);
        const double half = geo.natalInner * 0.84;
        const double halfX = half;
        const double halfY = half;
        painter.drawText(QRectF(c.x() - halfX, c.y() - halfY, halfX * 2.0, halfY * 2.0),
                         Qt::AlignCenter, transitCaption_);
    }

    painter.restore();
}

void ChartWidget::drawCircularRing(QPainter& painter, const CircularLayout& geo,
                                   const std::vector<RingPlanet>& items, double radius,
                                   double band) {
    if (items.empty()) return;

    struct Entry {
        jyotish::Planet planet = jyotish::Planet::Sun;
        double degree = 0.0;  // 恒星黄经，归一化到 0..360
        bool retrograde = false;
    };
    std::vector<Entry> entries;
    entries.reserve(items.size());
    for (const RingPlanet& item : items) {
        double degree = std::fmod(item.longitude, 360.0);
        if (degree < 0.0) degree += 360.0;
        entries.push_back({item.planet, degree, item.retrograde});
    }
    std::sort(entries.begin(), entries.end(), [](const Entry& a, const Entry& b) {
        return a.degree < b.degree;
    });

    // 字号跟环宽走：环越窄字越小，保证三层的上下错落能放得下。
    QFont ringFont = font();
    ringFont.setBold(true);
    ringFont.setPixelSize(std::clamp(static_cast<int>(band * 0.28), 9, 21));
    painter.setFont(ringFont);
    const QFontMetricsF metrics(ringFont);
    const double lineHeight = metrics.height();

    // 从最大空隙处展开，避免 0°/360° 交界被当成重叠。
    std::size_t startIndex = 0;
    double widestGap = -1.0;
    for (std::size_t i = 0; i < entries.size(); ++i) {
        const double next = (i + 1 < entries.size()) ? entries[i + 1].degree
                                                     : entries.front().degree + 360.0;
        const double gap = next - entries[i].degree;
        if (gap > widestGap) {
            widestGap = gap;
            startIndex = (i + 1) % entries.size();
        }
    }

    // 每层（内 / 中 / 外）最后落下的角度与半宽，用于判断是否挤在一起。
    std::array<double, 3> lastAngle{-1.0e9, -1.0e9, -1.0e9};
    std::array<double, 3> lastHalf{0.0, 0.0, 0.0};
    const double tierOffset = band * 0.33;
    const double ringOuter = (radius <= geo.natalOuter + 1.0e-6) ? geo.natalOuter : geo.transitOuter;
    // 文字必须整块落在环带内：边距随带宽走（约一成带宽，3.5–9px），
    // 基准位置再向外偏一点，既不压内外圆圈，也不贴着圈线。
    const double edgePad = std::clamp(band * 0.10, 3.5, 9.0);
    const double bandInner = radius - band * 0.5 + edgePad;
    const double bandOuter = radius + band * 0.5 - edgePad;
    const double baseRadius = radius + band * 0.04;

    std::vector<QRectF> placedText;  // 本环已落下的文字框，用来做压字复核
    double previousAngle = 0.0;
    for (std::size_t k = 0; k < entries.size(); ++k) {
        const Entry& entry = entries[(startIndex + k) % entries.size()];
        double angle = entry.degree;
        while (k > 0 && angle <= previousAngle) angle += 360.0;  // 展开成单调递增
        previousAngle = angle;

        const QString text = planetAbbreviation(entry.planet) + (entry.retrograde ? "R" : "");
        const double halfWidth = (metrics.horizontalAdvance(text) / 2.0 + 4.0);
        const double halfHeight = lineHeight / 2.0;
        // 文字框是水平的，斜向落位时四个角会比中心更靠内 / 更靠外；
        // 把四角在径向上的投影算出来，据此限定可用的半径区间。
        const double rad = entry.degree * 3.14159265358979323846 / 180.0;
        const double cosA = std::cos(rad);
        const double sinA = std::sin(rad);
        double innerReach = 1.0e9;
        double outerReach = -1.0e9;
        for (const double sx : {-1.0, 1.0}) {
            for (const double sy : {-1.0, 1.0}) {
                // 屏幕 y 轴向下，极坐标向上为正，故径向投影为 dx·cosθ − dy·sinθ。
                const double projection = sx * halfWidth * cosA - sy * halfHeight * sinA;
                innerReach = std::min(innerReach, projection);
                outerReach = std::max(outerReach, projection);
            }
        }
        const double rMin = bandInner - innerReach;
        const double rMax = bandOuter - outerReach;
        // 文字半宽换算成角度：越靠圆心，同样宽度占的角度越大。
        const double halfAngle = (halfWidth / std::max(1.0, baseRadius)) * 180.0 / 3.14159265358979323846;

        int tier = 1;  // 默认中间层
        for (int candidate = 0; candidate < 3; ++candidate) {
            const double span = angle - lastAngle[static_cast<std::size_t>(candidate)];
            if (lastAngle[static_cast<std::size_t>(candidate)] < -1.0e8 ||
                span >= (halfAngle + lastHalf[static_cast<std::size_t>(candidate)]) * 1.12) {
                tier = candidate;
                break;
            }
            if (candidate == 2) tier = 2;  // 三层都满：放最外层，宁可略挤也不丢字
        }

        // 先按层错开，再夹到环带允许的半径区间里，任何角度都不会压到内外圆圈。
        double r = baseRadius + (static_cast<double>(tier) - 1.0) * tierOffset;
        r = (rMin <= rMax) ? std::clamp(r, rMin, rMax) : (rMin + rMax) * 0.5;

        lastAngle[static_cast<std::size_t>(tier)] = angle;
        lastHalf[static_cast<std::size_t>(tier)] =
            (halfWidth / std::max(1.0, r)) * 180.0 / 3.14159265358979323846;

        const QPointF p = polarPoint(geo.center, r, entry.degree);

        // 精确度数的指向刻度：从环外缘向内引一小段。
        painter.setPen(QPen(kLine, 1.0));
        painter.drawLine(polarPoint(geo.center, ringOuter, entry.degree),
                         polarPoint(geo.center, ringOuter - band * 0.13, entry.degree));

        QRectF rect(p.x() - halfWidth, p.y() - lineHeight / 2.0, halfWidth * 2.0, lineHeight);

        // 三层错开仍可能压字：环带窄的时候，三层半径会被边距夹到只剩十来像素
        // （宽标签尤其明显，如「Ju」「KeR」）。这里拿实际文字框复核一次，
        // 压住就沿切向推开一小段；度数刻度线仍指在精确位置，移动的只是文字。
        if (overlapsPlaced(placedText, rect)) {
            const double maxShift = halfWidth * 1.2;
            for (int step = 1; step <= 10; ++step) {
                const double delta = step * 3.0;
                if (delta > maxShift) break;
                const QRectF right = rect.translated(delta, 0.0);
                if (insideBand(right, geo.center, bandInner, bandOuter) &&
                    !overlapsPlaced(placedText, right)) {
                    rect = right;
                    break;
                }
                const QRectF left = rect.translated(-delta, 0.0);
                if (insideBand(left, geo.center, bandInner, bandOuter) &&
                    !overlapsPlaced(placedText, left)) {
                    rect = left;
                    break;
                }
            }
        }
        placedText.push_back(rect);

        QColor ink = planetInk(entry.planet);
        if (hasHover_ && hoveredPlanet_ == entry.planet) ink = ink.darker(120);
        painter.setPen(ink);
        painter.drawText(rect, Qt::AlignCenter, text);

        if (entry.planet != jyotish::Planet::Ascendant) {
            placed_.push_back({entry.planet, rect.adjusted(-2, -1, 2, 1)});
        }
    }
}
