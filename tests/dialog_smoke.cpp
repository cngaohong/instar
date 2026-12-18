// 出生资料对话框的冒烟测试：
//   输入地名 → 候选列表被填充 → 选中后经纬度（度分秒）与时区自动回填；
//   逐字输入（中文输入法逐字提交）不能丢字，未收录的地名也能原样保留；
//   岁差下拉框能改变结果里的 Ayanamsa；手工改坐标会解除地名时区绑定。
// 只构造、不显示窗口，避免测试时弹窗。
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <string>

#include <QAbstractItemView>
#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QDateEdit>
#include <QDoubleSpinBox>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QSpinBox>

#include "BirthDataDialog.h"
#include "core/AstroTypes.h"
#include "core/DataPath.h"
#include "core/PlaceDatabase.h"

namespace {

void check(bool condition, const std::string& message) {
    if (!condition) {
        std::cerr << "dialog_smoke FAILED: " << message << "\n";
        std::abort();
    }
}

void checkNear(double actual, double expected, double tolerance, const std::string& message) {
    if (std::fabs(actual - expected) > tolerance) {
        std::cerr << "dialog_smoke FAILED: " << message << " (expected " << expected << ", got "
                  << actual << ")\n";
        std::abort();
    }
}

template <typename T>
T* need(QWidget& dialog, const char* name) {
    T* widget = dialog.findChild<T*>(name);
    if (widget == nullptr) {
        std::cerr << "dialog_smoke FAILED: widget not found: " << name << "\n";
        std::abort();
    }
    return widget;
}

}  // namespace

int main(int argc, char** argv) {
    QApplication app(argc, argv);

    const std::string dataDir = jyotish::defaultDataDirectory(argc > 0 ? argv[0] : "");
    check(!dataDir.empty(), "data directory found");
    check(jyotish::PlaceDatabase::instance().load(dataDir + "/cities.csv"), "cities.csv loads");

    jyotish::BirthData data;
    data.year = 1990;
    data.month = 1;
    data.day = 1;
    data.hour = 12;
    data.latitude = 39.9042;
    data.longitude = 116.4074;
    data.timezoneHours = 8.0;
    data.place = "北京";
    data.ayanamsa = jyotish::Ayanamsa::Lahiri;

    BirthDataDialog dialog(data, QString::fromUtf8("北京 · 中国（北京市）"), "Asia/Shanghai");

    auto* placeEdit = need<QLineEdit>(dialog, "placeEdit");
    auto* placeList = need<QListWidget>(dialog, "placeList");
    auto* timezoneLabel = need<QLabel>(dialog, "timezoneLabel");
    auto* ayanamsaCombo = need<QComboBox>(dialog, "ayanamsaCombo");
    auto* latitudeDegrees = need<QSpinBox>(dialog, "latitudeDegrees");
    auto* latitudeHemisphere = need<QComboBox>(dialog, "latitudeHemisphere");

    if (qEnvironmentVariableIsSet("JYOTISH_DIALOG_SHOT")) {
        dialog.grab().save(qEnvironmentVariable("JYOTISH_DIALOG_SHOT") + "-initial.png");
    }

    // 1) 初始状态：已选地名北京 → UTC+08:00，输入框里显示地名
    check(timezoneLabel->text().contains("UTC+08:00"), "initial timezone is UTC+08:00 for Beijing");
    check(placeEdit->text().contains(QString::fromUtf8("北京")), "place edit shows the current place");

    // 2) 输入 "Paris"：候选列表按检索结果填充，首项是巴黎
    placeEdit->setText("Paris");
    check(QMetaObject::invokeMethod(&dialog, "runPlaceSearch"), "runPlaceSearch is invokable");
    check(placeList->count() > 0, "typing a place name fills the candidate list");
    check(placeList->item(0)->text().contains(QString::fromUtf8("巴黎")), "Paris ranks first");
    check(placeList->item(0)->text().contains(QString::fromUtf8("法国")),
          "country suffix present in the candidate list");

    // 3) 选中首项：坐标与时区自动回填
    check(QMetaObject::invokeMethod(&dialog, "onPlaceRowActivated", Q_ARG(int, 0)),
          "onPlaceRowActivated is invokable");
    jyotish::BirthData paris = dialog.result();
    checkNear(paris.latitude, 48.8566, 0.01, "Paris latitude");
    checkNear(paris.longitude, 2.3522, 0.01, "Paris longitude");
    checkNear(paris.timezoneHours, 1.0, 1e-9, "Paris is UTC+01:00 in January");
    check(dialog.timezoneId() == "Europe/Paris", "timezone id follows the place");
    check(latitudeDegrees->value() == 48, "DMS degrees are filled from the place");
    check(timezoneLabel->text().contains("UTC+01:00"), "timezone label updated");
    check(timezoneLabel->text().contains("Europe/Paris"), "timezone label shows the zone id");
    check(placeEdit->text().contains(QString::fromUtf8("巴黎")), "chosen place is written back");

    // 3b) 逐字输入（等价于中文输入法一个一个字提交）：文字必须原样保留，不能被检索回写覆盖。
    placeEdit->clear();
    QString typed;
    for (const QChar ch : QString::fromUtf8("南宁")) {
        placeEdit->insert(QString(ch));
        typed.append(ch);
        check(QMetaObject::invokeMethod(&dialog, "runPlaceSearch"), "search runs while typing");
        check(placeEdit->text() == typed, "each keystroke survives the search");
    }
    check(placeList->count() > 0 && placeList->item(0)->text().contains(QString::fromUtf8("南宁")),
          "partial Chinese input already matches 南宁");

    // 3c) 完全不在库里的名字：允许输入并保留，列表给出提示。
    placeEdit->setText(QString::fromUtf8("我家后院"));
    check(QMetaObject::invokeMethod(&dialog, "runPlaceSearch"), "search runs for unknown text");
    check(placeEdit->text() == QString::fromUtf8("我家后院"), "unknown name is kept as typed");
    check(placeList->count() == 1 && (placeList->item(0)->flags() & Qt::ItemIsSelectable) == 0,
          "unknown name shows a non-selectable hint");
    check(dialog.result().place == std::string("我家后院"), "unknown name reaches the result as label");

    // 4) 地名检索还支持中文与前缀
    placeEdit->setText(QString::fromUtf8("东京"));
    check(QMetaObject::invokeMethod(&dialog, "runPlaceSearch"), "search after clearing");
    check(placeList->count() > 0 && placeList->item(0)->text().contains(QString::fromUtf8("东京")),
          "Chinese place names search too");

    // 4b) 乡镇级：输入「黑龙江省讷河市拉哈镇」，首项应是讷河市拉哈镇。
    placeEdit->setText(QString::fromUtf8("黑龙江省讷河市拉哈镇"));
    check(QMetaObject::invokeMethod(&dialog, "runPlaceSearch"), "township search runs");
    check(placeList->count() > 0, "township query fills the candidate list");
    check(placeList->item(0)->text().contains(QString::fromUtf8("讷河")), "township sits in Nehe");
    check(QMetaObject::invokeMethod(&dialog, "onPlaceRowActivated", Q_ARG(int, 0)),
          "township entry is selectable");
    const jyotish::BirthData laha = dialog.result();
    checkNear(laha.latitude, 48.20, 0.05, "Laha latitude");
    checkNear(laha.longitude, 124.583, 0.05, "Laha longitude");
    check(dialog.timezoneId() == "Asia/Shanghai", "Laha timezone");
    checkNear(laha.timezoneHours, 8.0, 1e-9, "Laha is UTC+08:00");
    // 可选：把当前界面抓成图片，方便肉眼检查输入框与候选列表排版（仅开发时用）。
    if (qEnvironmentVariableIsSet("JYOTISH_DIALOG_SHOT")) {
        const QString path = qEnvironmentVariable("JYOTISH_DIALOG_SHOT");
        dialog.grab().save(path + "-dialog.png");
        placeList->grab().save(path + "-popup.png");
    }

    // 5) 岁差：切到 KP，结果应同步
    bool kpFound = false;
    for (int i = 0; i < ayanamsaCombo->count(); ++i) {
        if (ayanamsaCombo->itemData(i).toInt() ==
            static_cast<int>(jyotish::Ayanamsa::Krishnamurti)) {
            ayanamsaCombo->setCurrentIndex(i);
            kpFound = true;
            break;
        }
    }
    check(kpFound, "KP is present in the ayanamsa list");
    check(dialog.result().ayanamsa == jyotish::Ayanamsa::Krishnamurti,
          "ayanamsa selection reaches the result");
    check(ayanamsaCombo->itemText(0).contains(QString::fromUtf8("拉希里")),
          "ayanamsa list is localised");

    // 6) 手工改纬度到南纬 35°00'00"：地名时区解除绑定，按经度估算
    auto* latitudeMinutes = need<QSpinBox>(dialog, "latitudeMinutes");
    auto* latitudeSeconds = need<QDoubleSpinBox>(dialog, "latitudeSeconds");
    latitudeDegrees->setValue(35);
    latitudeMinutes->setValue(0);
    latitudeSeconds->setValue(0.0);
    latitudeHemisphere->setCurrentIndex(1);  // S
    const jyotish::BirthData manual = dialog.result();
    checkNear(manual.latitude, -35.0, 1e-9, "manual DMS latitude reaches the result");
    check(dialog.timezoneId().isEmpty(), "manual coordinates unbind the place timezone");

    // 7) 出生日期可以直接敲：连续键入 20260315 应得到 2026-03-15（年份不能被下限截断）。
    auto* birthDate = need<QDateEdit>(dialog, "birthDate");
    birthDate->setSelectedSection(QDateTimeEdit::YearSection);
    const QString digits = "20260315";
    for (const QChar ch : digits) {
        QKeyEvent press(QEvent::KeyPress, Qt::Key_0 + ch.digitValue(), Qt::NoModifier, QString(ch));
        QApplication::sendEvent(birthDate, &press);
    }
    if (birthDate->date() != QDate(2026, 3, 15)) {
        std::cerr << "  typed date -> " << birthDate->date().toString("yyyy-MM-dd").toStdString()
                  << "\n";
    }
    check(birthDate->date() == QDate(2026, 3, 15), "birth date accepts a typed year like 2026");
    check(dialog.result().year == 2026, "typed year reaches the result");

    // 8) 夏令时勾选框：勾选后 result 带 daylightSaving=true，时区偏移仍是标准时。
    auto* daylight = need<QCheckBox>(dialog, "daylightSaving");
    daylight->setChecked(true);
    check(dialog.result().daylightSaving, "daylight saving checkbox reaches the result");
    checkNear(dialog.result().timezoneHours, 8.0, 1e-9,
              "daylight saving keeps timezone offset as standard time");
    daylight->setChecked(false);
    check(!dialog.result().daylightSaving, "daylight saving can be turned off");

    std::cout << "dialog_smoke OK (place search, DMS fill, ayanamsa switch, manual override, DST)\n";
    return 0;
}