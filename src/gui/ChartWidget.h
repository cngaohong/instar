#pragma once

#include <array>
#include <vector>

#include <QPoint>
#include <QWidget>

#include "core/AstroTypes.h"

class QContextMenuEvent;
class QTimer;

// 北印度式（菱形）星盘绘制控件。宫位固定、星座旋转：
// 第 1 宫永远在菱形上方中央，其余宫位逆时针排列。
//
// 版式参照 Shri Jyoti Star 的纸质风格：
//   · 米色纸底 + 棕褐细线；
//   · 每个宫格贴内角写「星座编号」（rashi 号，1 = 白羊）：宫位固定在盘面上、
//     星座随上升轮转，所以上升巨蟹时顶端正中那格写 4，而不是 1；
//   · 行星写成「缩写 度:分 宿缩写」，缩写按行星本身着色。
//
// 交互：
//   · 点行星 —— 它投出相位的宫位被标色：吉星绿、凶星红、中性黄；
//     宫内有行星就给行星着色，没行星就给宫铺一层浅色底。
//   · 点宫位数字 —— 该宫宫主星按落宫强弱变色并缓慢闪烁：
//     庙旺（入庙 / 擢升）绿、入弱红、其余黄。
class ChartWidget : public QWidget {
    Q_OBJECT

public:
    // 排盘方向：北印度式（菱形）与南印度式（四方格，星座固定）。
    enum class Style { NorthIndian, SouthIndian };

    explicit ChartWidget(QWidget* parent = nullptr);

    void setChart(const jyotish::VargaChart& chart);
    void setStyle(Style style);
    Style style() const { return style_; }
    // 语言切换后刷新悬浮提示与盘面文字。
    void refreshLanguage();

    // 上升点的恒星黄经。分盘的度数与宿不显示，但 D1 会把 As 写在第一宫。
    void setAscendantLongitude(double siderealLongitude);

    // 十二宫的 Sarvashtakavarga 分数（index 0 = 第 1 宫），
    // 南方盘外缘的「宫位名 + 分数」标注由此而来。
    void setSavScores(const std::array<int, 12>& sarvaByHouse);

    // 流年盘：改为圆形多环盘，内圈本命、外圈流年（Gochara），不再用方格。
    void setTransitOverlay(const std::vector<jyotish::PlanetPosition>& positions);
    void clearTransitOverlay();
    bool hasTransitOverlay() const { return transitMode_; }
    // 圆形盘中心的两三行文字（起盘时刻、大运链）。
    void setTransitCaption(const QString& caption);

    // 选中 / 取消选中某颗行星（外部驱动，便于测试与菜单联动）。
    void setSelectedPlanet(jyotish::Planet planet, bool selected);
    void clearSelection();
    bool hasSelection() const { return hasSelection_; }
    jyotish::Planet selectedPlanet() const { return selected_; }

    // 当前被选行星投出相位的宫位（1..12，升序）。无选中时为空。
    std::vector<int> highlightedHouses() const;

    // 某颗行星在盘面上的点击热区（最近一次绘制的位置）。没画出来则返回空矩形。
    QRectF planetHitRect(jyotish::Planet planet) const;

    // 宫位数字的点击热区（最近一次绘制的位置）。便于鼠标点选与测试。
    QRectF houseNumberRect(int house) const;

    // 宫主星：宫所在星座的主管行星。宫的编号无效时返回 Ascendant（表示没有）。
    jyotish::Planet houseLord(int house) const;

    // 该宫的星座编号（1 = 白羊 … 12 = 双鱼）。盘面上写的数字就是它，
    // 不是宫位编号——所以上升巨蟹时第一宫写 4。
    int signNumberOfHouse(int house) const;

    // 选中 / 取消选中某个宫（点宫位数字）。与行星选中互斥。
    void setSelectedHouse(int house, bool selected);
    void clearHouseSelection();
    bool hasHouseSelection() const { return hasHouseSelection_; }
    int selectedHouse() const { return selectedHouse_; }

    // 纸面（盘面矩形）在控件内的位置。打印时只取这一块，避免把灰底留白也印上去。
    QRect paperRect() const;

    // 行星的自然吉凶，供界面别处复用。
    enum class Nature { Benefic, Malefic, Neutral };
    static Nature natureOf(jyotish::Planet planet);
    // 从某行星所在宫出发，它相位覆盖的宫位偏移（1 = 自己所在宫）。
    static std::vector<int> drishtiOffsets(jyotish::Planet planet);

    // 宫主星落宫后的强弱：入庙 / 擢升 → Benefic（绿），入弱 → Malefic（红），
    // 其余（含罗睺、计都不主星座的情况）→ Neutral（黄）。
    Nature lordDignity(int house) const;

signals:
    void planetPicked(jyotish::Planet planet, bool selected);
    void housePicked(int house, bool selected);
    // 在盘面空白处右键：由主窗口弹出排盘/分区/YOGA/设置菜单。
    void blankContextMenu(const QPoint& globalPos);
    // 在行星上右键：由主窗口弹出「以此行星作为上升排盘」菜单。
    void planetContextMenu(jyotish::Planet planet, const QPoint& globalPos);

protected:
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void leaveEvent(QEvent* event) override;
    void contextMenuEvent(QContextMenuEvent* event) override;

private:
    struct Placed {
        jyotish::Planet planet = jyotish::Planet::Sun;
        QRectF rect;
    };

    // 圆形流年盘：由外向内的同心圆。
    //   outer        最外圆（星座编号带的外边界）
    //   numberRadius 星座编号所在半径（编号压在 30° 分界线上）
    //   transitOuter 流年环外缘 / transitInner 流年环内缘
    //   natalOuter   本命环外缘 / natalInner 中心圆半径
    struct CircularLayout {
        QPointF center;
        double outer = 0.0;
        double numberRadius = 0.0;
        double transitOuter = 0.0;
        double transitInner = 0.0;
        double natalOuter = 0.0;
        double natalInner = 0.0;
    };
    CircularLayout circularLayout() const;
    void drawCircularChart(QPainter& painter);

    // 北方 / 南方盘共用的盘面矩形：高度一致，北方盘宽高比 1.5 : 1，
    // 南方盘在宽度允许时更扁（最宽 2.82 : 1）。side 返回盘子边长（取短边）。
    QRectF chartBoxRect(double* side) const;

    // 环上的一颗行星（本命环与流年环共用）。
    struct RingPlanet {
        jyotish::Planet planet = jyotish::Planet::Sun;
        double longitude = 0.0;
        bool retrograde = false;
    };
    void drawCircularRing(QPainter& painter, const CircularLayout& geo,
                          const std::vector<RingPlanet>& items, double radius, double band);

    // 行星落点（用于点击命中），每次重绘时刷新。
    std::vector<Placed> placed_;
    // 宫位数字的命中区（1..12，下标 0 起），每次重绘时刷新。
    std::array<QRectF, 12> numberRects_{};
    bool hasHover_ = false;
    jyotish::Planet hoveredPlanet_ = jyotish::Planet::Sun;

    jyotish::VargaChart chart_;

    bool hasSelection_ = false;
    jyotish::Planet selected_ = jyotish::Planet::Sun;

    // 宫位选中：宫主星缓慢闪烁。
    bool hasHouseSelection_ = false;
    int selectedHouse_ = 0;
    double blinkPhase_ = 0.0;
    QTimer* blinkTimer_ = nullptr;

    double ascendantLongitude_ = 0.0;
    bool hasAscendant_ = false;
    Style style_ = Style::NorthIndian;

    // 南印度盘外缘标注所需的十二宫 SAV 分数。
    std::array<int, 12> savScores_{};
    bool hasSavScores_ = false;

    // 流年
    bool transitMode_ = false;
    std::vector<jyotish::PlanetPosition> transitPositions_;
    QString transitCaption_;
};
