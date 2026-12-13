// 流年页「当前」实时跟随的冒烟测试：
//   1) 默认不跟随，日期标签已带时分秒；
//   2) 勾选「当前」后，时刻每秒走动且始终贴着系统钟；
//   3) 实时刷新复用表格单元格（不整表重建，避免闪烁）；
//   4) 再点一下取消勾选，时刻停住。
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <string>

#include <QApplication>
#include <QDateTime>
#include <QEventLoop>
#include <QAction>
#include <QLabel>
#include <QPushButton>
#include <QTabWidget>
#include <QTableWidget>
#include <QTime>
#include <QTimer>

#include "MainWindow.h"
#include "core/DataPath.h"
#include "core/EphemerisPath.h"

namespace {

void check(bool condition, const std::string& message) {
    if (!condition) {
        std::cerr << "annual_live_smoke FAILED: " << message << "\n";
        std::abort();
    }
}

template <typename T>
T* need(QWidget& window, const char* name) {
    T* widget = window.findChild<T*>(name);
    if (widget == nullptr) {
        std::cerr << "annual_live_smoke FAILED: widget not found: " << name << "\n";
        std::abort();
    }
    return widget;
}

void waitFor(int milliseconds) {
    QEventLoop loop;
    QTimer::singleShot(milliseconds, &loop, &QEventLoop::quit);
    loop.exec();
}

}  // namespace

int main(int argc, char** argv) {
    // 自动运行的心跳默认 5 秒，测试里调快到 300ms，断言才不至于等一整分钟。
    qputenv("JYOTISH_TRANSIT_AUTO_MS", "300");
    QApplication app(argc, argv);

    const char* self = argc > 0 ? argv[0] : "";
    MainWindow window(jyotish::defaultEphemerisPath(self), jyotish::defaultDataDirectory(self));
    window.showAnnualTab();

    auto* nowButton = need<QPushButton>(window, "transitNowButton");
    auto* dateLabel = need<QLabel>(window, "transitBarDate");
    auto* table = need<QTableWidget>(window, "annualTransitTable");

    // 1) 竖条日期已精确到秒，且默认不跟随。
    check(dateLabel->text().contains(':'), "date label shows hh:mm:ss");
    check(!nowButton->isChecked(), "live follow is off by default");
    check(table->rowCount() > 0 && table->item(0, 1) != nullptr, "transit table is filled");
    QTableWidgetItem* firstCell = table->item(0, 1);

    // 2) 勾选后立刻对齐系统钟，随后每秒走动。
    nowButton->click();
    check(nowButton->isChecked(), "click turns live follow on");
    const QTime shownImmediately = QTime::fromString(dateLabel->text().section('\n', 1), "HH:mm:ss");
    check(shownImmediately.isValid() &&
              std::abs(shownImmediately.secsTo(QTime::currentTime())) <= 2,
          "time matches the wall clock right after clicking");

    waitFor(2100);
    const QString first = dateLabel->text();
    waitFor(1200);
    const QString second = dateLabel->text();
    check(first != second, "time ticks while live");

    // 3) 每秒刷新不应重建表格。
    check(table->item(0, 1) == firstCell, "table cells are reused instead of rebuilt");

    // 4) 时刻仍在系统钟附近。
    const QTime shown = QTime::fromString(second.section('\n', 1), "HH:mm:ss");
    check(shown.isValid() && std::abs(shown.secsTo(QTime::currentTime())) <= 3,
          "shown time keeps following the wall clock");

    // 5) 取消勾选即冻结在当时的时刻。
    nowButton->click();
    check(!nowButton->isChecked(), "second click turns live follow off");
    const QString frozen = dateLabel->text();
    waitFor(1400);
    check(dateLabel->text() == frozen, "time stays put after stopping");

    // 6) 跨度里含「小时 / 分钟」：点一下按对应粒度移动参考时刻。
    auto momentOf = [dateLabel]() {
        const QStringList parts = dateLabel->text().split('\n');
        return QDateTime(QDate::fromString(parts.value(0).trimmed(), "yyyy-MM-dd"),
                         QTime::fromString(parts.value(1).trimmed(), "HH:mm:ss"));
    };
    auto clickStep = [&window](int id) {
        auto* button = window.findChild<QPushButton*>(QString("transitStep%1").arg(id));
        check(button != nullptr, "step button exists");
        button->click();
    };

    const QDateTime beforeMinute = momentOf();
    check(beforeMinute.isValid(), "reference moment parses from the bar");
    clickStep(5);  // 分钟
    const QDateTime afterMinute = momentOf();
    check(beforeMinute.secsTo(afterMinute) == 60, "minute span advances the moment by 60s");

    clickStep(4);  // 小时
    const QDateTime afterHour = momentOf();
    check(afterMinute.secsTo(afterHour) == 3600, "hour span advances the moment by 3600s");

    // 7) 连点 ▶ 三下 → 按当前跨度自动前进（此时是「小时」档），再点一下暂停。
    auto* nextButton = need<QPushButton>(window, "transitNextButton");
    auto* autoLabel = need<QLabel>(window, "transitAutoLabel");
    check(!autoLabel->isVisibleTo(&window), "auto-run hint hidden by default");

    const QDateTime beforeStreak = momentOf();
    nextButton->click();
    nextButton->click();
    nextButton->click();
    check(autoLabel->isVisibleTo(&window), "triple click turns auto-run on");
    check(beforeStreak.secsTo(momentOf()) == 3 * 3600,
          "each click of the triple steps one hour span");

    const QDateTime autoStart = momentOf();
    waitFor(450);  // 至少触发一次 300ms 心跳
    const QDateTime autoTick = momentOf();
    check(autoTick > autoStart, "auto-run advances the moment on its own");
    check(autoStart.secsTo(autoTick) >= 3600, "auto-run keeps the selected hour span");

    nextButton->click();  // 自动运行中点一下 = 暂停
    check(!autoLabel->isVisibleTo(&window), "clicking again stops auto-run");
    const QDateTime frozenAuto = momentOf();
    waitFor(800);
    check(momentOf() == frozenAuto, "moment freezes after auto-run stops");

    // 8) 自动间隔跟跨度挂钩：年 3s、日 2s（解除测试用的统一提速，看真实节拍）。
    qunsetenv("JYOTISH_TRANSIT_AUTO_MS");
    clickStep(1);  // 年
    nextButton->click();
    nextButton->click();
    nextButton->click();
    check(autoLabel->isVisibleTo(&window), "auto-run on for year span");
    check(autoLabel->text().contains("3s"), "year span runs at 3s");
    nextButton->click();  // 停

    clickStep(3);  // 日
    nextButton->click();
    nextButton->click();
    nextButton->click();
    check(autoLabel->text().contains("2s"), "day span runs at 2s");
    const QDateTime dayStart = momentOf();
    waitFor(2400);  // 至少一次 2s 心跳
    check(dayStart.secsTo(momentOf()) >= 86400, "day span ticks once within 2.4s");
    nextButton->click();  // 停

    // 9) 流年页只留「流年」一个页签；从菜单切到别的页后页签全部恢复。
    auto* tabs = need<QTabWidget>(window, "dataTabs");
    int visibleTabs = 0;
    QString visibleText;
    for (int i = 0; i < tabs->count(); ++i) {
        if (tabs->isTabVisible(i)) {
            ++visibleTabs;
            visibleText = tabs->tabText(i);
        }
    }
    check(visibleTabs == 1, "annual page keeps a single tab");
    check(visibleText == QString::fromUtf8("流年"), "the remaining tab is 流年");

    QWidget* annualPage = tabs->currentWidget();
    QAction* planetsAction = nullptr;
    for (QAction* action : window.findChildren<QAction*>()) {
        if (action->text() == QString::fromUtf8("行星")) {
            planetsAction = action;
            break;
        }
    }
    check(planetsAction != nullptr, "planets menu action exists");
    planetsAction->trigger();
    int restoredTabs = 0;
    for (int i = 0; i < tabs->count(); ++i) {
        if (tabs->isTabVisible(i)) ++restoredTabs;
    }
    check(restoredTabs == tabs->count(), "switching through the menu restores every tab");
    check(tabs->currentWidget() != annualPage, "the page really switched away");

    // 再从菜单回到流年页：页签又只剩「流年」。
    QAction* annualAction = nullptr;
    for (QAction* action : window.findChildren<QAction*>()) {
        if (action->text() == QString::fromUtf8("流年")) {
            annualAction = action;
            break;
        }
    }
    check(annualAction != nullptr, "annual menu action exists");
    annualAction->trigger();
    int backToAnnual = 0;
    for (int i = 0; i < tabs->count(); ++i) {
        if (tabs->isTabVisible(i)) ++backToAnnual;
    }
    check(backToAnnual == 1 && tabs->currentWidget() == annualPage,
          "returning to the annual page hides the other tabs again");

    std::cout << "annual_live_smoke passed\n";
    return 0;
}
