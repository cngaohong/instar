#include <QAbstractButton>
#include <QAction>
#include <QApplication>
#include <QComboBox>
#include <QCommandLineParser>
#include <QDate>
#include <QDialog>
#include <QFile>
#include <QIcon>
#include <QLabel>
#include <QMenu>
#include <QPushButton>
#include <QStatusBar>
#include <QTabWidget>
#include <QTableWidget>
#include <QTextStream>
#include <QTimer>
#include <QTreeWidget>
#include <QTreeWidgetItemIterator>

#include "MainWindow.h"
#include "core/DataPath.h"
#include "core/EphemerisPath.h"

namespace {

// 是否含中日韩统一表意文字（开发期检查英文界面是否还有中文残留）。
bool hasCjk(const QString& text) {
    for (const QChar c : text) {
        const ushort code = c.unicode();
        if (code >= 0x3400 && code <= 0x9FFF) return true;
    }
    return false;
}

// 把窗口上仍含中文的文案全部导出，便于逐个补齐 I18n 表。
void dumpChineseText(QWidget* root, const QString& path) {
    QStringList out;
    auto add = [&out](const QString& where, const QString& text) {
        if (!text.isEmpty() && hasCjk(text)) out << where + "\t" + text;
    };
    for (QAction* action : root->findChildren<QAction*>()) add("action", action->text());
    for (QLabel* label : root->findChildren<QLabel*>()) add("label:" + label->objectName(), label->text());
    for (QAbstractButton* button : root->findChildren<QAbstractButton*>()) add("button", button->text());
    for (QMenu* menu : root->findChildren<QMenu*>()) add("menu", menu->title());
    for (QTabWidget* tabs : root->findChildren<QTabWidget*>()) {
        for (int i = 0; i < tabs->count(); ++i) add("tab", tabs->tabText(i));
    }
    for (QComboBox* combo : root->findChildren<QComboBox*>()) {
        for (int i = 0; i < combo->count(); ++i) {
            add("combo:" + combo->objectName(), combo->itemText(i));
        }
    }
    for (QTableWidget* table : root->findChildren<QTableWidget*>()) {
        for (int column = 0; column < table->columnCount(); ++column) {
            if (QTableWidgetItem* item = table->horizontalHeaderItem(column)) {
                add("header:" + table->objectName(), item->text());
            }
        }
        for (int row = 0; row < table->rowCount(); ++row) {
            for (int column = 0; column < table->columnCount(); ++column) {
                if (QTableWidgetItem* item = table->item(row, column)) {
                    add(QString("cell:%1[%2,%3]").arg(table->objectName()).arg(row).arg(column),
                        item->text());
                }
            }
        }
    }
    for (QTreeWidget* tree : root->findChildren<QTreeWidget*>()) {
        for (QTreeWidgetItemIterator it(tree); *it != nullptr; ++it) {
            for (int column = 0; column < tree->columnCount(); ++column) {
                add("tree:" + tree->objectName(), (*it)->text(column));
            }
        }
    }
    if (root->windowTitle().size() > 0) add("window", root->windowTitle());
    if (auto* main = qobject_cast<MainWindow*>(root)) {
        add("status", main->statusBar()->currentMessage());
    }
    QFile file(path);
    if (file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QTextStream stream(&file);
        stream << out.join("\n") << "\n";
    }
}

}  // namespace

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
    // 开发用：JYOTISH_SHOT_DIALOG=<路径> 打开出生资料对话框后抓图退出，便于核对文案。
    if (qEnvironmentVariableIsSet("JYOTISH_SHOT_DIALOG")) {
        const QString path = qEnvironmentVariable("JYOTISH_SHOT_DIALOG") + "-dialog.png";
        QTimer::singleShot(900, [path] {
            for (QWidget* widget : QApplication::topLevelWidgets()) {
                auto* dialog = qobject_cast<QDialog*>(widget);
                if (dialog == nullptr || !dialog->isVisible()) continue;
                dialog->grab().save(path);
                dialog->reject();  // 结束模态循环，让应用正常退出
                QCoreApplication::quit();
                return;
            }
        });
        window.openBirthDialog();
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
        // 开发用：JYOTISH_SHOT_TAB=<序号> 先把主数据页切到指定标签（0=行星 …）再抓图。
        if (qEnvironmentVariableIsSet("JYOTISH_SHOT_TAB")) {
            const int shotTab = qEnvironmentVariableIntValue("JYOTISH_SHOT_TAB");
            if (auto* tabs = window.findChild<QWidget*>("dataTabs")) {
                if (auto* tabWidget = qobject_cast<QTabWidget*>(tabs)) {
                    tabWidget->setCurrentIndex(shotTab);
                }
            }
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
    // 开发用：JYOTISH_DUMP_TEXT=<文件> 把窗口上仍含中文的文案导出后退出。
    if (qEnvironmentVariableIsSet("JYOTISH_DUMP_TEXT")) {
        const QString path = qEnvironmentVariable("JYOTISH_DUMP_TEXT");
        const QString tabArg = qEnvironmentVariable("JYOTISH_SHOT_TAB");
        QTimer::singleShot(1200, &window, [&window, path, tabArg] {
            if (!tabArg.isEmpty()) {
                if (auto* tabs = window.findChild<QTabWidget*>("dataTabs")) {
                    tabs->setCurrentIndex(tabArg.toInt());
                }
            }
            dumpChineseText(&window, path);
            QCoreApplication::quit();
        });
    }
    return app.exec();
}
