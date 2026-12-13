#include <QApplication>
#include <QCommandLineParser>
#include <QDate>
#include <QDialog>
#include <QIcon>
#include <QPushButton>
#include <QTabWidget>
#include <QTimer>

#include "MainWindow.h"
#include "core/DataPath.h"
#include "core/EphemerisPath.h"

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    app.setApplicationName("instar");
    app.setOrganizationName("Local");
    // 窗口/任务栏图标：北极星。图标已编进 Qt 资源，不依赖外部文件。
    app.setWindowIcon(QIcon(":/app.ico"));

    QCommandLineParser parser;
    parser.setApplicationDescription("Vedic astrology chart studio");
    parser.addHelpOption();
    parser.addOption(QCommandLineOption({"v", "varga"},
                                        "Initial divisional chart, e.g. 9 for Navamsha",
                                        "division"));
    parser.addOption(QCommandLineOption("shadbala", "Open the Shadbala table on startup"));
    parser.addOption(QCommandLineOption("ashtakavarga",
                                        "Open the Ashtakavarga (BAV/SAV) view on startup"));
    parser.addOption(QCommandLineOption("transit",
                                        "Open the dasha lord bindus / transit view on startup"));
    parser.addOption(QCommandLineOption("ephemeris",
                                        "Open the ephemeris / panchanga view on startup"));
    parser.addOption(QCommandLineOption("dasha",
                                        "Open the Vimshottari dasha timeline view on startup"));
    parser.addOption(QCommandLineOption("annual",
                                        "Open the annual transit view with outer-ring overlay"));
    parser.addOption(QCommandLineOption("input",
                                        "Open the birth data dialog on startup"));
    // 注意：--style 是 Qt 自带选项（widget style），这里改用 --chart-style。
    parser.addOption(QCommandLineOption({"chart-style", "chartstyle"},
                                        "Chart style: north or south", "chart-style"));
    parser.addOption(QCommandLineOption("lang", "UI language: zh, en or sa", "lang"));
    parser.addOption(QCommandLineOption("place",
                                        "Birth place name, e.g. Tokyo / 北京 / New York",
                                        "name"));
    parser.addOption(QCommandLineOption("ayanamsa",
                                        "Sidereal mode key: lahiri, raman, kp, fagan, truechitra, "
                                        "yukteshwar, jnbhasin, truepushya",
                                        "key"));
    parser.addOption(QCommandLineOption("date",
                                        "Reference date for the transit view, e.g. 2030-06-01",
                                        "date"));
    parser.process(app);

    MainWindow window(jyotish::defaultEphemerisPath(argv[0]), jyotish::defaultDataDirectory(argv[0]));
    if (parser.isSet("shadbala")) window.showShadbalaTab();
    if (parser.isSet("ashtakavarga")) window.showAshtakavargaTab();
    if (parser.isSet("transit")) window.showTransitTab();
    if (parser.isSet("dasha")) window.showDashaTab();
    if (parser.isSet("annual")) window.showAnnualTab();
    if (parser.isSet("ephemeris")) window.showEphemerisTab();
    if (parser.isSet("date")) {
        const QDate date = QDate::fromString(parser.value("date"), "yyyy-MM-dd");
        if (date.isValid()) window.setReferenceDate(date);
    }
    if (parser.isSet("varga")) {
        bool ok = false;
        const int division = parser.value("varga").toInt(&ok);
        if (ok) window.setInitialVarga(division);
    }
    if (parser.isSet("place")) window.setPlaceByName(parser.value("place"));
    if (parser.isSet("ayanamsa")) window.setAyanamsaByName(parser.value("ayanamsa"));
    if (parser.isSet("chart-style")) {
        window.setChartStyleByName(parser.value("chart-style"));
    }
    if (parser.isSet("lang")) window.setLanguageByName(parser.value("lang"));
    // 启动即最大化（占满桌面可用区域，任务栏仍可见）。
    window.showMaximized();
    // 开发用：JYOTISH_PRINT_PDF / JYOTISH_PRINT_PNG 设了就直接出一页星盘纸。
    if (qEnvironmentVariableIsSet("JYOTISH_PRINT_PDF") ||
        qEnvironmentVariableIsSet("JYOTISH_PRINT_PNG")) {
        QTimer::singleShot(600, &window, [&window] { window.printChart(); });
    }
    if (parser.isSet("input")) {
        QTimer::singleShot(0, &window, [&window] { window.openBirthDialog(); });
    }
    // 开发用：JYOTISH_SHOT_BOOKS=<路径> 单独抓「推荐书籍」星图书单，抓完即退。
    if (qEnvironmentVariableIsSet("JYOTISH_SHOT_BOOKS")) {
        const QString path = qEnvironmentVariable("JYOTISH_SHOT_BOOKS") + "-books.png";
        QTimer::singleShot(650, &window, [&window, path] {
            QTimer::singleShot(650, [path] {
                for (QWidget* widget : QApplication::topLevelWidgets()) {
                    auto* dialog = qobject_cast<QDialog*>(widget);
                    if (dialog == nullptr || !dialog->isVisible()) continue;
                    dialog->grab().save(path);
                    dialog->close();
                    QCoreApplication::quit();
                    return;
                }
            });
            window.showBookList();
        });
    }
    // 开发用：JYOTISH_SHOT=<路径> 时把窗口抓成 PNG 后退出，便于无人值守检查界面。
    // JYOTISH_SHOT_NOW=1 会先点亮「当前」实时跟随，JYOTISH_SHOT_AUTO=1 则连点 ▶ 三下，
    // 隔一会儿再抓，用来核对实时 / 自动运行时的界面。
    if (qEnvironmentVariableIsSet("JYOTISH_SHOT")) {
        const QString path = qEnvironmentVariable("JYOTISH_SHOT") + "-main.png";
        const bool clickNow = qEnvironmentVariableIntValue("JYOTISH_SHOT_NOW") != 0;
        const bool clickAuto = qEnvironmentVariableIntValue("JYOTISH_SHOT_AUTO") != 0;
        // 开发用：JYOTISH_SHOT_QUERY=1 先把星历页切到「星历查询」子页再抓图。
        if (qEnvironmentVariableIntValue("JYOTISH_SHOT_QUERY") != 0) {
            if (auto* tabs = window.findChild<QTabWidget*>("epheTabs")) tabs->setCurrentIndex(2);
        }
        if (clickNow) {
            QTimer::singleShot(850, &window, [&window] {
                if (auto* button = window.findChild<QPushButton*>("transitNowButton")) {
                    button->click();
                }
            });
        }
        if (clickAuto) {
            QTimer::singleShot(850, &window, [&window] {
                if (auto* button = window.findChild<QPushButton*>("transitNextButton")) {
                    button->click();
                    button->click();
                    button->click();
                }
            });
        }
        QTimer::singleShot(clickNow ? 2600 : (clickAuto ? 1600 : 900), &window,
                           [&window, path] {
                               window.grab().save(path);
                               QCoreApplication::quit();
                           });
    }
    return app.exec();
}
