// 星盘控件的冒烟测试：
//   吉凶归类、各行星的相位宫位、点击选中/取消、选中后的高亮宫位。
// 不显示窗口，靠 grab() 触发一次绘制来填充点击热区。
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <vector>

#include <QApplication>
#include <QContextMenuEvent>
#include <QElapsedTimer>
#include <QMouseEvent>
#include <QObject>

#include "ChartWidget.h"
#include "core/AstroTypes.h"
#include "core/VargaCalculator.h"

namespace {

int failures = 0;

void check(bool condition, const char* what) {
    if (condition) {
        std::cout << "  ok   " << what << "\n";
    } else {
        std::cout << "  FAIL " << what << "\n";
        ++failures;
    }
}

void checkHouses(const std::vector<int>& actual, const std::vector<int>& expected,
                 const char* what) {
    const bool same = actual == expected;
    check(same, what);
    if (!same) {
        std::cout << "        得到:";
        for (int h : actual) std::cout << " " << h;
        std::cout << "  期望:";
        for (int h : expected) std::cout << " " << h;
        std::cout << "\n";
    }
}

jyotish::PlanetPosition makePosition(jyotish::Planet planet, int sign, double degree) {
    jyotish::PlanetPosition position;
    position.planet = planet;
    position.sign = sign;
    position.degreesInSign = degree;
    position.siderealLongitude = sign * 30.0 + degree;
    return position;
}

// 1990-01-01 12:00 南宁那张盘的分布（上升双鱼），用来验证相位落宫。
jyotish::VargaChart sampleChart() {
    jyotish::VargaChart chart;
    chart.division = 1;
    chart.ascendantSign = 11;
    chart.planets = {
        makePosition(jyotish::Planet::Sun, 8, 16.757),
        makePosition(jyotish::Planet::Moon, 10, 5.071),
        makePosition(jyotish::Planet::Mercury, 9, 2.043),
        makePosition(jyotish::Planet::Venus, 9, 12.545),
        makePosition(jyotish::Planet::Mars, 7, 16.048),
        makePosition(jyotish::Planet::Jupiter, 2, 11.477),
        makePosition(jyotish::Planet::Saturn, 8, 21.900),
        makePosition(jyotish::Planet::Rahu, 9, 23.145),
        makePosition(jyotish::Planet::Ketu, 3, 23.145),
    };
    return chart;
}

// 宫主星庙旺 / 入弱用的盘：上升双鱼，第 1 宫主木星擢升（巨蟹）、
// 第 6 宫主太阳入弱（天秤）、第 11 宫主土星入庙（水瓶）。
jyotish::VargaChart dignityChart() {
    jyotish::VargaChart chart;
    chart.division = 1;
    chart.ascendantSign = 11;
    chart.planets = {
        makePosition(jyotish::Planet::Jupiter, 3, 12.0),    // 擢升于巨蟹 → 第 5 宫
        makePosition(jyotish::Planet::Sun, 6, 8.0),         // 入弱于天秤 → 第 8 宫
        makePosition(jyotish::Planet::Saturn, 10, 5.0),     // 入庙于水瓶 → 第 12 宫
        makePosition(jyotish::Planet::Mars, 0, 4.0),        // 入庙于白羊 → 第 2 宫
        makePosition(jyotish::Planet::Venus, 3, 20.0),      // 中性（巨蟹非其庙旺）→ 第 5 宫
    };
    return chart;
}

// 让计时器跑一会儿，好让闪烁走到较亮的相位再抓图。
void pump(int milliseconds) {
    QElapsedTimer timer;
    timer.start();
    while (timer.elapsed() < milliseconds) {
        QApplication::processEvents(QEventLoop::AllEvents, 10);
    }
}

}  // namespace

int main(int argc, char** argv) {
    QApplication app(argc, argv);

    std::cout << "吉凶归类\n";
    check(ChartWidget::natureOf(jyotish::Planet::Jupiter) == ChartWidget::Nature::Benefic,
          "木星是吉星");
    check(ChartWidget::natureOf(jyotish::Planet::Venus) == ChartWidget::Nature::Benefic,
          "金星是吉星");
    check(ChartWidget::natureOf(jyotish::Planet::Saturn) == ChartWidget::Nature::Malefic,
          "土星是凶星");
    check(ChartWidget::natureOf(jyotish::Planet::Mars) == ChartWidget::Nature::Malefic,
          "火星是凶星");
    check(ChartWidget::natureOf(jyotish::Planet::Mercury) == ChartWidget::Nature::Neutral,
          "水星是中性");

    std::cout << "相位宫位（整宫制）\n";
    {
        const auto sun = ChartWidget::drishtiOffsets(jyotish::Planet::Sun);
        checkHouses(sun, {7}, "太阳只相位第 7 宫");
        const auto mars = ChartWidget::drishtiOffsets(jyotish::Planet::Mars);
        checkHouses(mars, {4, 7, 8}, "火星相位 4/7/8");
        const auto jupiter = ChartWidget::drishtiOffsets(jyotish::Planet::Jupiter);
        checkHouses(jupiter, {5, 7, 9}, "木星相位 5/7/9");
        const auto saturn = ChartWidget::drishtiOffsets(jyotish::Planet::Saturn);
        checkHouses(saturn, {3, 7, 10}, "土星相位 3/7/10");
    }

    ChartWidget widget;
    widget.resize(780, 820);
    widget.setChart(sampleChart());
    widget.setAscendantLongitude(334.77);  // 双鱼 4°46′
    widget.grab();  // 触发一次绘制，行星热区才有值

    std::cout << "选中木星（落第 4 宫，吉）\n";
    widget.setSelectedPlanet(jyotish::Planet::Jupiter, true);
    check(widget.hasSelection(), "选中状态生效");
    checkHouses(widget.highlightedHouses(), {8, 10, 12}, "木星相位笼罩第 8、10、12 宫");

    std::cout << "选中土星（落第 10 宫，凶）\n";
    widget.setSelectedPlanet(jyotish::Planet::Saturn, true);
    checkHouses(widget.highlightedHouses(), {4, 7, 12}, "土星相位笼罩第 4、7、12 宫");

    std::cout << "选中太阳（落第 10 宫）\n";
    widget.setSelectedPlanet(jyotish::Planet::Sun, true);
    checkHouses(widget.highlightedHouses(), {4}, "太阳只罩第 4 宫");

    std::cout << "选中水星（落第 11 宫，中性）\n";
    widget.setSelectedPlanet(jyotish::Planet::Mercury, true);
    checkHouses(widget.highlightedHouses(), {5}, "水星只罩第 5 宫");

    std::cout << "鼠标点击行星\n";
    widget.setSelectedPlanet(jyotish::Planet::Jupiter, false);
    widget.grab();
    const QRectF jupiterRect = widget.planetHitRect(jyotish::Planet::Jupiter);
    check(!jupiterRect.isNull(), "木星在盘面上有热区");
    if (!jupiterRect.isNull()) {
        const QPointF point = jupiterRect.center();
        QMouseEvent press(QEvent::MouseButtonPress, point, widget.mapToGlobal(point),
                          Qt::LeftButton, Qt::LeftButton, Qt::NoModifier);
        QApplication::sendEvent(&widget, &press);
        check(widget.hasSelection() && widget.selectedPlanet() == jyotish::Planet::Jupiter,
              "点中木星即选中");
        checkHouses(widget.highlightedHouses(), {8, 10, 12}, "点击后的高亮与直接选中一致");

        // 再点一次取消
        QMouseEvent again(QEvent::MouseButtonPress, point, widget.mapToGlobal(point),
                          Qt::LeftButton, Qt::LeftButton, Qt::NoModifier);
        QApplication::sendEvent(&widget, &again);
        check(!widget.hasSelection(), "再点一次取消选中");

        // 点空白处取消
        widget.setSelectedPlanet(jyotish::Planet::Saturn, true);
        const QPointF blank(6, 6);
        QMouseEvent blankClick(QEvent::MouseButtonPress, blank, widget.mapToGlobal(blank),
                               Qt::LeftButton, Qt::LeftButton, Qt::NoModifier);
        QApplication::sendEvent(&widget, &blankClick);
        check(!widget.hasSelection(), "点空白处取消选中");
    }

    std::cout << "换盘后清空选择\n";
    widget.setSelectedPlanet(jyotish::Planet::Saturn, true);
    widget.setChart(sampleChart());
    check(!widget.hasSelection(), "setChart 会清掉旧选择");
    check(widget.planetHitRect(jyotish::Planet::Ascendant).isNull(), "上升不参与点击选中");

    std::cout << "宫主星与庙旺入弱\n";
    {
        ChartWidget noble;
        noble.resize(780, 820);
        noble.setChart(dignityChart());
        noble.setAscendantLongitude(334.77);
        noble.grab();

        // 盘面上的数字是星座编号，不是宫位编号：上升双鱼（12）时第一宫写 12。
        check(noble.signNumberOfHouse(1) == 12, "上升双鱼 → 第一宫写 12");
        check(noble.signNumberOfHouse(2) == 1, "第二宫写 1（白羊）");
        check(noble.signNumberOfHouse(12) == 11, "第十二宫写 11（水瓶）");

        // 用户报的那张盘：1971-06-01 08:35，上升巨蟹（第 4 号星座）。
        ChartWidget cancer;
        cancer.resize(780, 820);
        jyotish::VargaChart cancerChart = dignityChart();
        cancerChart.ascendantSign = 3;  // 巨蟹
        cancer.setChart(cancerChart);
        cancer.grab();
        check(cancer.signNumberOfHouse(1) == 4, "上升巨蟹 → 第一宫写 4");
        check(cancer.signNumberOfHouse(2) == 5, "上升巨蟹 → 第二宫写 5");

        check(noble.houseLord(1) == jyotish::Planet::Jupiter, "第 1 宫（双鱼）主星是木星");
        check(noble.houseLord(6) == jyotish::Planet::Sun, "第 6 宫（狮子）主星是太阳");
        check(noble.houseLord(11) == jyotish::Planet::Saturn, "第 11 宫（摩羯）主星是土星");
        check(noble.houseLord(0) == jyotish::Planet::Ascendant, "宫号无效时没有宫主星");

        check(noble.lordDignity(1) == ChartWidget::Nature::Benefic, "木星擢升于巨蟹 → 庙旺（绿）");
        check(noble.lordDignity(6) == ChartWidget::Nature::Malefic, "太阳入弱于天秤 → 入弱（红）");
        check(noble.lordDignity(11) == ChartWidget::Nature::Benefic,
              "土星入庙于水瓶 → 庙旺（绿）");
        check(noble.lordDignity(2) == ChartWidget::Nature::Benefic, "火星入庙于白羊 → 庙旺（绿）");
        check(noble.lordDignity(3) == ChartWidget::Nature::Neutral,
              "金星落巨蟹既非庙旺也非入弱 → 中性（黄）");

        std::cout << "点击宫位数字\n";
        const QRectF numberRect = noble.houseNumberRect(6);
        check(!numberRect.isNull(), "宫位数字有热区");
        if (!numberRect.isNull()) {
            const QPointF point = numberRect.center();
            QMouseEvent press(QEvent::MouseButtonPress, point, noble.mapToGlobal(point),
                              Qt::LeftButton, Qt::LeftButton, Qt::NoModifier);
            QApplication::sendEvent(&noble, &press);
            check(noble.hasHouseSelection() && noble.selectedHouse() == 6,
                  "点中数字即选中该宫");
            check(!noble.hasSelection(), "选中宫位时行星选中被收起");

            QMouseEvent again(QEvent::MouseButtonPress, point, noble.mapToGlobal(point),
                              Qt::LeftButton, Qt::LeftButton, Qt::NoModifier);
            QApplication::sendEvent(&noble, &again);
            check(!noble.hasHouseSelection(), "再点一次取消宫位选中");

            // 选中宫位后点行星：宫位选中让位给行星。
            QApplication::sendEvent(&noble, &press);
            const QRectF sunRect = noble.planetHitRect(jyotish::Planet::Sun);
            if (!sunRect.isNull()) {
                const QPointF sunPoint = sunRect.center();
                QMouseEvent sunClick(QEvent::MouseButtonPress, sunPoint,
                                     noble.mapToGlobal(sunPoint), Qt::LeftButton, Qt::LeftButton,
                                     Qt::NoModifier);
                QApplication::sendEvent(&noble, &sunClick);
                check(noble.hasSelection() && !noble.hasHouseSelection(),
                      "点行星后宫位选中被收起");
            }
        }

        if (qEnvironmentVariableIsSet("JYOTISH_CHART_SHOT")) {
            const QString prefix = qEnvironmentVariable("JYOTISH_CHART_SHOT");
            cancer.grab().save(prefix + "-cancer.png");
            noble.clearSelection();
            noble.setSelectedHouse(6, true);   // 太阳入弱 → 红色闪烁
            pump(950);                         // 让闪烁走到最亮处再抓
            noble.grab().save(prefix + "-house-weak.png");
            noble.setSelectedHouse(1, true);   // 木星庙旺 → 绿色闪烁
            pump(950);
            noble.grab().save(prefix + "-house-strong.png");
            noble.clearHouseSelection();
        }
    }

    if (qEnvironmentVariableIsSet("JYOTISH_CHART_SHOT")) {
        const QString prefix = qEnvironmentVariable("JYOTISH_CHART_SHOT");
        widget.setSelectedPlanet(jyotish::Planet::Saturn, true);
        widget.grab().save(prefix + "-malefic.png");
        widget.setSelectedPlanet(jyotish::Planet::Jupiter, true);
        widget.grab().save(prefix + "-benefic.png");
        widget.clearSelection();
        widget.grab().save(prefix + "-plain.png");
    }

    std::cout << "盘面尺寸：北方 1.5 : 1、南方与北方等高\n";
    {
        ChartWidget sized;
        sized.resize(1200, 800);
        sized.setChart(sampleChart());
        sized.setAscendantLongitude(334.77);

        const QRect north = sized.paperRect();
        check(!north.isEmpty(), "北方盘有纸面区域");
        const double ratio = (north.height() > 0)
                                 ? static_cast<double>(north.width()) / north.height()
                                 : 0.0;
        check(std::abs(ratio - 1.5) < 0.05, "北方盘宽高比是 1.5 : 1");
        check(north.right() < sized.width() && north.bottom() < sized.height(),
              "北方盘不越出控件");

        sized.setStyle(ChartWidget::Style::SouthIndian);
        const QRect south = sized.paperRect();
        check(!south.isEmpty(), "南方盘有纸面区域");
        check(std::abs(south.height() - north.height()) <= 2, "南方盘与北方盘等高");
        check(south.width() >= north.width(), "南方盘不窄于北方盘");
        check(south.right() < sized.width() && south.bottom() < sized.height(),
              "南方盘不越出控件");
    }

    // 行星上右键应发出 planetContextMenu 信号；空白处右键发出 blankContextMenu。
    {
        ChartWidget menuWidget;
        menuWidget.resize(1200, 800);
        menuWidget.setChart(sampleChart());
        menuWidget.setAscendantLongitude(334.77);
        menuWidget.grab();

        int planetMenuCount = 0;
        int blankMenuCount = 0;
        jyotish::Planet rightClicked = jyotish::Planet::Sun;
        QObject::connect(&menuWidget, &ChartWidget::planetContextMenu,
                         [&](jyotish::Planet p, const QPoint&) {
                             ++planetMenuCount;
                             rightClicked = p;
                         });
        QObject::connect(&menuWidget, &ChartWidget::blankContextMenu,
                         [&](const QPoint&) { ++blankMenuCount; });

        const QRectF sunRect = menuWidget.planetHitRect(jyotish::Planet::Sun);
        check(!sunRect.isNull(), "太阳有可命中的热区");
        QContextMenuEvent sunEvent(QContextMenuEvent::Mouse, sunRect.center().toPoint(),
                                   sunRect.center().toPoint());
        QApplication::sendEvent(&menuWidget, &sunEvent);
        check(planetMenuCount == 1, "行星右键发出 planetContextMenu");
        check(rightClicked == jyotish::Planet::Sun, "右键携带的是被点中的行星");

        QContextMenuEvent blankEvent(QContextMenuEvent::Mouse, QPoint(2, 2), QPoint(2, 2));
        QApplication::sendEvent(&menuWidget, &blankEvent);
        check(blankMenuCount == 1, "空白处右键仍发出 blankContextMenu");
    }

    if (failures == 0) {
        std::cout << "chart_widget_smoke OK\n";
        return 0;
    }
    std::cout << failures << " 项失败\n";
    return 1;
}
