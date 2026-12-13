// 星历页的界面冒烟测试：
//   1) 起始日期默认是出生日；
//   2) 年 / 月 / 日三个输入框可以任意改（含 2xxx 年），表格立刻跟着走；
//   3) 改过日期后再触发重算（改天数），日期不能被强行拉回出生日；
//   4) 年份切换时日期上限自动收紧（2 月不会出现 30/31 日）。
#include <cstdlib>
#include <iostream>
#include <string>

#include <QAction>
#include <QApplication>
#include <QPushButton>
#include <QSpinBox>
#include <QDate>
#include <QLabel>
#include <QMenu>
#include <QMenuBar>
#include <QTabWidget>
#include <QTableWidget>
#include <QToolBar>

#include "MainWindow.h"
#include "core/DataPath.h"
#include "core/EphemerisPath.h"

namespace {

void check(bool condition, const std::string& message) {
    if (!condition) {
        std::cerr << "ephemeris_ui_smoke FAILED: " << message << "\n";
        std::abort();
    }
}

template <typename T>
T* need(QWidget& window, const char* name) {
    T* widget = window.findChild<T*>(name);
    if (widget == nullptr) {
        std::cerr << "ephemeris_ui_smoke FAILED: widget not found: " << name << "\n";
        std::abort();
    }
    return widget;
}

}  // namespace

int main(int argc, char** argv) {
    QApplication app(argc, argv);

    const char* self = argc > 0 ? argv[0] : "";
    MainWindow window(jyotish::defaultEphemerisPath(self), jyotish::defaultDataDirectory(self));

    auto* year = need<QSpinBox>(window, "epheYear");
    auto* month = need<QSpinBox>(window, "epheMonth");
    auto* day = need<QSpinBox>(window, "epheDay");
    auto* days = need<QSpinBox>(window, "epheDays");
    auto* table = need<QTableWidget>(window, "ephemerisTable");

    // 1) 默认打开就是「今天 + 连续 30 天」
    const QDate today = QDate::currentDate();
    check(year->value() == today.year() && month->value() == today.month() &&
              day->value() == today.day(),
          "start date defaults to today");
    check(days->value() == 30, "day span defaults to thirty days");
    check(table->rowCount() == 30, "thirty rows by default");
    check(table->item(0, 0) != nullptr &&
              table->item(0, 0)->text().contains(today.toString("yyyy-MM-dd")),
          "first row is today");

    // 1.5) 启动默认：出生时刻 = 此刻，地点 = 北京，窗口最大化。
    auto* infoBar = need<QLabel>(window, "infoBar");
    check(infoBar->text().contains(today.toString("yyyy-MM-dd")),
          "info bar shows today as the birth date");
    check(infoBar->text().contains(QString::fromUtf8("北京")),
          "info bar shows Beijing as the birth place");

    // 2) 任意年份可直接改（2xxx 不再受 1752 年下限影响）
    year->setValue(2026);
    month->setValue(3);
    day->setValue(5);
    check(table->item(0, 0)->text().contains("2026-03-05"),
          "table follows a typed 2026-03-05 start date");

    // 3) 重算不应把日期拉回出生日
    days->setValue(20);
    check(year->value() == 2026 && month->value() == 3 && day->value() == 5,
          "custom start date survives a recalculation");
    check(table->rowCount() == 20, "row count follows the day span");
    check(table->item(0, 0)->text().contains("2026-03-05"), "start date kept after recalculation");

    // 4) 2 月只有 28/29 天
    month->setValue(2);
    check(day->maximum() == 28 || day->maximum() == 29, "February clamps the day range");
    year->setValue(2024);
    check(day->maximum() == 29, "leap February allows the 29th");
    day->setValue(29);
    year->setValue(2023);
    check(day->value() <= 28, "non-leap February pulls the day back to 28");

    // 4.5) 「出生日」按钮仍可切回出生日（启动默认即此刻，所以就是今天），重算后保持。
    auto* birthButton = need<QPushButton>(window, "epheBirthDate");
    birthButton->click();
    check(year->value() == today.year() && month->value() == today.month() &&
              day->value() == today.day(),
          "birth-date button returns to the birth date");
    days->setValue(10);
    check(year->value() == today.year() && day->value() == today.day(),
          "birth-date mode survives a recalculation");

    // 5) 工具栏：菜单栏下面一行，七个图标按钮分三组。
    auto* toolBar = need<QToolBar>(window, "mainToolBar");
    int iconButtons = 0;
    int separators = 0;
    QStringList labels;
    for (QAction* action : toolBar->actions()) {
        if (action->isSeparator()) {
            ++separators;
            continue;
        }
        ++iconButtons;
        check(!action->icon().isNull(), "toolbar button has an icon");
        labels << action->text();
    }
    check(iconButtons == 8, "toolbar has eight icon buttons");
    check(separators == 2, "toolbar buttons are grouped into three blocks");
    check(labels.contains("本命盘"), "toolbar returns to the birth chart");
    check(labels.contains("星历查询"), "toolbar opens the ephemeris query page");
    check(labels.contains("流年") && labels.contains("合盘"),
          "toolbar opens the transit and synastry pages");

    // 6) 本命盘按钮：从流年页点一下回到行星页，页签全部恢复。
    auto* tabs = need<QTabWidget>(window, "dataTabs");
    auto* annualAction = [&]() -> QAction* {
        for (QAction* action : toolBar->actions()) {
            if (action->text() == "流年") return action;
        }
        return nullptr;
    }();
    check(annualAction != nullptr, "toolbar has the transit action");
    if (annualAction != nullptr) {
        annualAction->trigger();
        check(tabs->currentWidget() == tabs->widget(6),
              "transit action opens the annual page");
        int visible = 0;
        for (int i = 0; i < tabs->count(); ++i) visible += tabs->isTabVisible(i) ? 1 : 0;
        check(visible == 1, "annual page keeps a single tab visible");

        auto* natalAction = [&]() -> QAction* {
            for (QAction* action : toolBar->actions()) {
                if (action->text() == "本命盘") return action;
            }
            return nullptr;
        }();
        check(natalAction != nullptr, "toolbar has the birth chart action");
        if (natalAction != nullptr) {
            natalAction->trigger();
            check(tabs->currentWidget() == tabs->widget(0), "birth chart action returns to the first page");
            visible = 0;
            for (int i = 0; i < tabs->count(); ++i) visible += tabs->isTabVisible(i) ? 1 : 0;
            check(visible == tabs->count(), "leaving the annual page restores every tab");
        }
    }

    // 7) 星历查询按钮：切到星历页（页签第 2 个），星盘让位。
    auto* ephemerisAction = [&]() -> QAction* {
        for (QAction* action : toolBar->actions()) {
            if (action->text() == "星历查询") return action;
        }
        return nullptr;
    }();
    check(ephemerisAction != nullptr, "toolbar has the ephemeris action");
    if (ephemerisAction != nullptr) {
        ephemerisAction->trigger();
        check(tabs->currentWidget() == tabs->widget(1),
              "ephemeris action opens the ephemeris page");
    }

    // 8) 帮助菜单里有「推荐书籍…」，能打开星图书单。
    bool hasBookEntry = false;
    for (QAction* action : window.menuBar()->actions()) {
        QMenu* menu = action->menu();
        if (menu == nullptr) continue;
        for (QAction* item : menu->actions()) {
            if (item->text().startsWith(QStringLiteral("推荐书籍"))) hasBookEntry = true;
        }
    }
    check(hasBookEntry, "help menu offers the recommended books");

    std::cout << "ephemeris_ui_smoke OK (typed dates, no snap-back, month length, toolbar)\n";
    return 0;
}
