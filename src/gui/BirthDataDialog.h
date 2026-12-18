#pragma once

#include <QDialog>
#include <QList>
#include <QString>

#include "core/AstroTypes.h"
#include "core/PlaceDatabase.h"

class QCheckBox;
class QComboBox;
class QDateEdit;
class QDoubleSpinBox;
class QLabel;
class QLineEdit;
class QListWidget;
class QSpinBox;
class QTimeEdit;
class QTimer;

// 出生资料对话框：日期时间、地名检索、度分秒经纬度、时区与岁差。
//
// 地名是一行普通输入框（placeEdit）+ 弹出候选列表（placeList）。
// 输入框的文字永远不由程序回写：中文输入法逐字提交、光标与选区都不受影响，
// 任意文字都能输入并保留；列表只负责显示检索结果，点选或回车才回填经纬度与时区。
class BirthDataDialog : public QDialog {
    Q_OBJECT

public:
    BirthDataDialog(const jyotish::BirthData& data, const QString& placeLabel,
                    const QString& timezoneId, QWidget* parent = nullptr);

    jyotish::BirthData result() const;
    QString placeLabel() const { return placeLabel_; }
    QString timezoneId() const { return timezoneId_; }

private slots:
    void onPlaceTextEdited(const QString& text);
    void runPlaceSearch();
    void onPlaceRowActivated(int row);
    void onCoordinatesChanged();
    void onDateTimeChanged();
    void onManualTimezoneToggled(bool manual);
    void onDaylightSavingToggled(bool checked);
    void accept() override;

private:
    void refillPlaces(const QString& query);
    void showPlaceList();
    void hidePlaceList();
    void movePlaceSelection(int delta);
    void applyPlace(const jyotish::PlaceEntry& entry);
    void pushDmsToEditors(double latitude, double longitude);
    double latitudeFromEditors() const;
    double longitudeFromEditors() const;
    void refreshTimezone();
    void updateTimezoneLabel(int offsetSeconds, bool daylight, const QString& note);
    bool eventFilter(QObject* watched, QEvent* event) override;

    QDateEdit* dateEdit_ = nullptr;
    QTimeEdit* timeEdit_ = nullptr;
    QLineEdit* placeEdit_ = nullptr;
    QListWidget* placeList_ = nullptr;
    QTimer* placeDebounce_ = nullptr;
    QLabel* placeNote_ = nullptr;
    QList<const jyotish::PlaceEntry*> placeResults_;

    QSpinBox* latitudeDegrees_ = nullptr;
    QSpinBox* latitudeMinutes_ = nullptr;
    QDoubleSpinBox* latitudeSeconds_ = nullptr;
    QComboBox* latitudeHemisphere_ = nullptr;

    QSpinBox* longitudeDegrees_ = nullptr;
    QSpinBox* longitudeMinutes_ = nullptr;
    QDoubleSpinBox* longitudeSeconds_ = nullptr;
    QComboBox* longitudeHemisphere_ = nullptr;

    QCheckBox* manualTimezone_ = nullptr;
    QDoubleSpinBox* timezoneSpin_ = nullptr;
    QCheckBox* daylightSaving_ = nullptr;
    QLabel* timezoneLabel_ = nullptr;
    QComboBox* ayanamsaCombo_ = nullptr;

    QString placeLabel_;
    QString timezoneId_;
    // 标准时偏移（不含夏令时）；夏令时单独由 daylightSaving_ 表示 +1 小时。
    double offsetHours_ = 0.0;
    bool daylightNow_ = false;
    // 用户（或存档）显式指定过夏令时后，不再被时区库自动检测覆盖。
    bool daylightManuallySet_ = false;
    bool suppressPlaceSearch_ = false;
    bool updatingCoordinates_ = false;
};
