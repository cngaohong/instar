#include "BirthDataDialog.h"

#include <algorithm>
#include <cmath>

#include <QCheckBox>
#include <QComboBox>
#include <QDateEdit>
#include <QDateTime>
#include <QDateTimeEdit>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QEvent>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QColor>
#include <QMessageBox>
#include <QPushButton>
#include <QSpinBox>
#include <QTimeEdit>
#include <QTimeZone>
#include <QTimer>
#include <QVBoxLayout>

#include "I18n.h"
#include "core/Ayanamsa.h"
#include "core/Coordinate.h"

namespace {

// UTC 偏移（秒）→ "UTC+08:00"
QString formatOffset(int offsetSeconds) {
    const int sign = offsetSeconds < 0 ? -1 : 1;
    const int total = std::abs(offsetSeconds);
    const int hours = total / 3600;
    const int minutes = (total % 3600) / 60;
    return QString("UTC%1%2:%3")
        .arg(sign < 0 ? "-" : "+")
        .arg(hours, 2, 10, QChar('0'))
        .arg(minutes, 2, 10, QChar('0'));
}

QString hemisphereText(bool latitude, bool positive) {
    if (latitude) return positive ? I18n::tr("N 北纬") : I18n::tr("S 南纬");
    return positive ? I18n::tr("E 东经") : I18n::tr("W 西经");
}

QString placeHintText() {
    const std::size_t total = jyotish::PlaceDatabase::instance().size();
    if (total == 0) return I18n::tr("地名库未加载：可直接输入地名，再手工填写下面的经纬度。");
    return I18n::tr("边输入边检索（中文 / 拼音 / 英文，含乡镇级，共 %1 条）；"
                   "选中条目后经纬度与时区自动填好，也可以只手工填坐标。")
        .arg(static_cast<qulonglong>(total));
}

// 列表里的一行：地名 · 国家（行政区）　48.20N　124.58E
QString placeRowText(const jyotish::PlaceEntry& entry) {
    return QString("%1　%2°%3　%4°%5")
        .arg(I18n::placeLabel(QString::fromStdString(entry.displayName())))
        .arg(std::fabs(entry.latitude), 0, 'f', 2)
        .arg(entry.latitude < 0 ? "S" : "N")
        .arg(std::fabs(entry.longitude), 0, 'f', 2)
        .arg(entry.longitude < 0 ? "W" : "E");
}

}  // namespace

BirthDataDialog::BirthDataDialog(const jyotish::BirthData& data, const QString& placeLabel,
                                 const QString& timezoneId, QWidget* parent)
    : QDialog(parent), placeLabel_(placeLabel), timezoneId_(timezoneId) {
    setWindowTitle(I18n::tr("出生资料"));
    setMinimumWidth(620);

    auto* mainLayout = new QVBoxLayout(this);

    // 日期与时间
    auto* timeRow = new QHBoxLayout();
    dateEdit_ = new QDateEdit(QDate(data.year, data.month, data.day), this);
    dateEdit_->setObjectName("birthDate");
    dateEdit_->setCalendarPopup(true);
    dateEdit_->setDisplayFormat("yyyy-MM-dd");
    dateEdit_->setDateRange(QDate(1600, 1, 1), QDate(2400, 12, 31));
    timeEdit_ = new QTimeEdit(QTime(data.hour, data.minute, static_cast<int>(data.second)), this);
    timeEdit_->setObjectName("birthTime");
    timeEdit_->setDisplayFormat("HH:mm:ss");
    timeRow->addWidget(new QLabel(I18n::tr("出生日期"), this));
    timeRow->addWidget(dateEdit_);
    timeRow->addSpacing(12);
    timeRow->addWidget(new QLabel(I18n::tr("出生时间"), this));
    timeRow->addWidget(timeEdit_);
    timeRow->addStretch(1);
    mainLayout->addLayout(timeRow);

    // 地名：普通输入框 + 弹出候选列表（不用可编辑 QComboBox，
    // 因为每敲一个字就重建列表会把输入法正在拼的字和光标状态一起清掉）。
    auto* placeBox = new QGroupBox(I18n::tr("出生地（直接输入地名，列表里点选即带出经纬度与时区）"), this);
    auto* placeLayout = new QVBoxLayout(placeBox);
    placeEdit_ = new QLineEdit(placeBox);
    placeEdit_->setObjectName("placeEdit");
    placeEdit_->setPlaceholderText(I18n::tr("任意输入，如：北京 / 拉哈镇 / 讷河 / Shanghai / New York（也可只填坐标）"));
    placeEdit_->setClearButtonEnabled(true);
    placeEdit_->setMinimumWidth(460);
    placeEdit_->installEventFilter(this);
    placeLayout->addWidget(placeEdit_);

    placeList_ = new QListWidget(placeBox);
    placeList_->setObjectName("placeList");
    placeList_->setFocusPolicy(Qt::NoFocus);  // 焦点留在输入框，才能一直往下打字
    placeList_->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    placeList_->setUniformItemSizes(true);
    placeList_->setFixedHeight(150);
    placeLayout->addWidget(placeList_);

    placeDebounce_ = new QTimer(this);
    placeDebounce_->setSingleShot(true);
    placeDebounce_->setInterval(140);

    placeNote_ = new QLabel(placeBox);
    placeNote_->setObjectName("placeNote");
    placeNote_->setWordWrap(true);
    placeNote_->setStyleSheet("color:#666;");
    placeNote_->setText(placeHintText());
    placeLayout->addWidget(placeNote_);
    mainLayout->addWidget(placeBox);

    refillPlaces(QString());
    if (!placeLabel_.isEmpty()) placeEdit_->setText(I18n::placeLabel(placeLabel_));

    // 经纬度（度分秒）
    auto* coordinateBox = new QGroupBox(I18n::tr("经纬度（度分秒）"), this);
    auto* coordinateForm = new QFormLayout(coordinateBox);

    auto buildDmsRow = [this](int maxDegrees, bool latitude, QSpinBox*& degrees, QSpinBox*& minutes,
                              QDoubleSpinBox*& seconds, QComboBox*& hemisphere) {
        auto* row = new QWidget(this);
        auto* layout = new QHBoxLayout(row);
        layout->setContentsMargins(0, 0, 0, 0);
        degrees = new QSpinBox(row);
        degrees->setObjectName(latitude ? "latitudeDegrees" : "longitudeDegrees");
        degrees->setRange(0, maxDegrees);
        degrees->setSuffix("°");
        minutes = new QSpinBox(row);
        minutes->setObjectName(latitude ? "latitudeMinutes" : "longitudeMinutes");
        minutes->setRange(0, 59);
        minutes->setSuffix("'");
        seconds = new QDoubleSpinBox(row);
        seconds->setObjectName(latitude ? "latitudeSeconds" : "longitudeSeconds");
        seconds->setRange(0.0, 59.99);
        seconds->setDecimals(2);
        seconds->setSingleStep(1.0);
        seconds->setSuffix("\"");
        hemisphere = new QComboBox(row);
        hemisphere->setObjectName(latitude ? "latitudeHemisphere" : "longitudeHemisphere");
        hemisphere->addItem(hemisphereText(latitude, true), true);
        hemisphere->addItem(hemisphereText(latitude, false), false);
        layout->addWidget(degrees);
        layout->addWidget(minutes);
        layout->addWidget(seconds);
        layout->addWidget(hemisphere);
        layout->addStretch(1);
        return row;
    };

    coordinateForm->addRow(I18n::tr("纬度"),
                           buildDmsRow(90, true, latitudeDegrees_, latitudeMinutes_,
                                       latitudeSeconds_, latitudeHemisphere_));
    coordinateForm->addRow(I18n::tr("经度"),
                           buildDmsRow(180, false, longitudeDegrees_, longitudeMinutes_,
                                       longitudeSeconds_, longitudeHemisphere_));
    mainLayout->addWidget(coordinateBox);

    // 时区
    auto* zoneBox = new QGroupBox(I18n::tr("时区"), this);
    auto* zoneLayout = new QVBoxLayout(zoneBox);
    auto* zoneRow = new QHBoxLayout();
    manualTimezone_ = new QCheckBox(I18n::tr("手动指定"), zoneBox);
    manualTimezone_->setObjectName("manualTimezone");
    daylightSaving_ = new QCheckBox(I18n::tr("夏令时 (+1小时)"), zoneBox);
    daylightSaving_->setObjectName("daylightSaving");
    daylightSaving_->setToolTip(I18n::tr("出生当时当地实行夏令时（钟表拨快 1 小时），勾选后从钟表时间中扣除 1 小时。历史夏令时（如中国 1986–1991）时区库可能不会自动识别，请手动勾选。"));
    timezoneSpin_ = new QDoubleSpinBox(zoneBox);
    timezoneSpin_->setRange(-12.0, 14.0);
    timezoneSpin_->setDecimals(2);
    timezoneSpin_->setSingleStep(0.5);
    timezoneSpin_->setSuffix(I18n::tr(" 小时"));
    timezoneSpin_->setEnabled(false);
    zoneRow->addWidget(manualTimezone_);
    zoneRow->addWidget(timezoneSpin_);
    zoneRow->addWidget(daylightSaving_);
    zoneRow->addStretch(1);
    zoneLayout->addLayout(zoneRow);
    timezoneLabel_ = new QLabel(zoneBox);
    timezoneLabel_->setObjectName("timezoneLabel");
    timezoneLabel_->setWordWrap(true);
    timezoneLabel_->setStyleSheet("color:#666;");
    zoneLayout->addWidget(timezoneLabel_);
    mainLayout->addWidget(zoneBox);

    // 岁差
    auto* ayanamsaBox = new QGroupBox(I18n::tr("岁差（Ayanamsa）"), this);
    auto* ayanamsaForm = new QFormLayout(ayanamsaBox);
    ayanamsaCombo_ = new QComboBox(ayanamsaBox);
    ayanamsaCombo_->setObjectName("ayanamsaCombo");
    for (const auto& info : jyotish::ayanamsaList()) {
        ayanamsaCombo_->addItem(QString::fromUtf8(info.chinese), static_cast<int>(info.id));
        ayanamsaCombo_->setItemData(ayanamsaCombo_->count() - 1,
                                    QString::fromUtf8(info.name), Qt::ToolTipRole);
    }
    ayanamsaCombo_->setCurrentIndex(static_cast<int>(data.ayanamsa));
    ayanamsaForm->addRow(I18n::tr("恒星黄道基准"), ayanamsaCombo_);
    mainLayout->addWidget(ayanamsaBox);

    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    buttons->button(QDialogButtonBox::Ok)->setText(I18n::tr("确定"));
    buttons->button(QDialogButtonBox::Cancel)->setText(I18n::tr("取消"));
    mainLayout->addWidget(buttons);

    connect(buttons, &QDialogButtonBox::accepted, this, &BirthDataDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &BirthDataDialog::reject);
    connect(placeEdit_, &QLineEdit::textEdited, this, &BirthDataDialog::onPlaceTextEdited);
    connect(placeDebounce_, &QTimer::timeout, this, &BirthDataDialog::runPlaceSearch);
    connect(placeList_, &QListWidget::itemClicked, this,
            [this](QListWidgetItem* item) { onPlaceRowActivated(placeList_->row(item)); });
    connect(manualTimezone_, &QCheckBox::toggled, this, &BirthDataDialog::onManualTimezoneToggled);
    connect(daylightSaving_, &QCheckBox::toggled, this, &BirthDataDialog::onDaylightSavingToggled);
    connect(dateEdit_, &QDateEdit::dateChanged, this, [this](const QDate&) { onDateTimeChanged(); });
    connect(timeEdit_, &QTimeEdit::timeChanged, this, [this](const QTime&) { onDateTimeChanged(); });

    for (QSpinBox* box : {latitudeDegrees_, latitudeMinutes_, longitudeDegrees_, longitudeMinutes_}) {
        connect(box, &QSpinBox::valueChanged, this, [this](int) { onCoordinatesChanged(); });
    }
    for (QDoubleSpinBox* box : {latitudeSeconds_, longitudeSeconds_}) {
        connect(box, &QDoubleSpinBox::valueChanged, this, [this](double) { onCoordinatesChanged(); });
    }
    for (QComboBox* box : {latitudeHemisphere_, longitudeHemisphere_}) {
        connect(box, &QComboBox::currentIndexChanged, this, [this](int) { onCoordinatesChanged(); });
    }

    pushDmsToEditors(data.latitude, data.longitude);
    // 存档/调用方显式带来的夏令时状态优先于时区库自动检测。
    daylightManuallySet_ = data.daylightSaving;
    daylightSaving_->setChecked(data.daylightSaving);
    refreshTimezone();
    I18n::apply(this);
}

void BirthDataDialog::onPlaceTextEdited(const QString& text) {
    if (suppressPlaceSearch_) return;
    // 每敲一个键都扫十几万条会卡；延迟 140ms，整词输完再检索。
    placeDebounce_->start();
    if (text.trimmed().isEmpty()) refillPlaces(QString());
}

void BirthDataDialog::runPlaceSearch() {
    refillPlaces(placeEdit_->text());
}

void BirthDataDialog::refillPlaces(const QString& query) {
    placeResults_.clear();
    placeList_->clear();
    const QString trimmed = query.trimmed();
    if (trimmed.isEmpty()) {
        auto* hint = new QListWidgetItem(I18n::tr("输入地名后这里显示候选，例如：北京 / 拉哈镇 / Nanning / Paris"),
                                         placeList_);
        hint->setFlags(Qt::NoItemFlags);
        hint->setForeground(QColor(0x99, 0x99, 0x99));
        hint->setTextAlignment(Qt::AlignCenter);
        placeNote_->setText(placeHintText());
        return;
    }

    const auto results =
        jyotish::PlaceDatabase::instance().search(trimmed.toStdString(), 40);
    for (const auto* entry : results) {
        placeResults_.append(entry);
        new QListWidgetItem(placeRowText(*entry), placeList_);
    }

    if (placeResults_.isEmpty()) {
        auto* hint = new QListWidgetItem(
            I18n::tr("未找到「%1」，可直接用这个名字并手工填经纬度").arg(trimmed), placeList_);
        hint->setFlags(Qt::NoItemFlags);
        placeNote_->setText(
            I18n::tr("未找到「%1」。这个名字会原样保留，请手动填写下面的经纬度与时区。").arg(trimmed));
        return;
    }

    placeNote_->setText(I18n::tr("找到 %1 条，点一下（或按回车）即回填经纬度与时区。")
                            .arg(placeResults_.size()));
    showPlaceList();
}

void BirthDataDialog::showPlaceList() {
    if (placeList_->count() == 0) return;
    placeList_->scrollToTop();
    if (placeList_->currentRow() < 0) placeList_->setCurrentRow(0);
}

void BirthDataDialog::hidePlaceList() {
    // 列表常驻在对话框里，这里只是取消高亮，不清内容（清内容会让用户视觉上"闪一下"）。
    placeList_->setCurrentRow(-1);
}

void BirthDataDialog::movePlaceSelection(int delta) {
    if (placeResults_.isEmpty()) return;
    const int last = static_cast<int>(placeResults_.size()) - 1;
    int row = placeList_->currentRow() + delta;
    row = std::max(0, std::min(row, last));
    placeList_->setCurrentRow(row);
    placeList_->scrollToItem(placeList_->currentItem());
}

void BirthDataDialog::onPlaceRowActivated(int row) {
    if (row < 0 || row >= placeResults_.size()) return;
    applyPlace(*placeResults_.at(row));
    hidePlaceList();
}

void BirthDataDialog::applyPlace(const jyotish::PlaceEntry& entry) {
    placeLabel_ = QString::fromStdString(entry.displayName());
    timezoneId_ = QString::fromStdString(entry.timezone);
    QString note = I18n::tr("已选用 %1　时区 %2").arg(I18n::placeLabel(placeLabel_), timezoneId_);
    if (entry.population > 0) note += I18n::tr("　人口约 %1").arg(entry.population);
    if (entry.tier >= 2) note += I18n::tr("　（仅有罗马字，可用拼音检索）");
    placeNote_->setText(note);
    pushDmsToEditors(entry.latitude, entry.longitude);
    // 回填显示名时不能再触发一次检索。
    suppressPlaceSearch_ = true;
    placeEdit_->setText(I18n::placeLabel(placeLabel_));
    suppressPlaceSearch_ = false;
    refreshTimezone();
}

// 上下键在候选列表里走、回车取当前项、Esc 收列表；输入框本身的文字一律不动。
bool BirthDataDialog::eventFilter(QObject* watched, QEvent* event) {
    if (watched != placeEdit_) return QDialog::eventFilter(watched, event);

    if (event->type() == QEvent::KeyPress) {
        auto* key = static_cast<QKeyEvent*>(event);
        const bool hasResults = !placeResults_.isEmpty();
        switch (key->key()) {
            case Qt::Key_Down:
                if (!hasResults) return false;
                if (placeList_->currentRow() < 0) {
                    placeList_->setCurrentRow(0);
                } else {
                    movePlaceSelection(1);
                }
                return true;
            case Qt::Key_Up:
                if (!hasResults || placeList_->currentRow() < 0) return false;
                movePlaceSelection(-1);
                return true;
            case Qt::Key_Return:
            case Qt::Key_Enter: {
                const int row = placeList_->currentRow();
                if (row >= 0 && row < placeResults_.size()) {
                    onPlaceRowActivated(row);
                    return true;
                }
                return false;  // 没有高亮候选时交给对话框默认按钮
            }
            default:
                break;
        }
    }
    return QDialog::eventFilter(watched, event);
}

void BirthDataDialog::pushDmsToEditors(double latitude, double longitude) {
    updatingCoordinates_ = true;
    const jyotish::Dms lat = jyotish::splitDms(latitude);
    const jyotish::Dms lon = jyotish::splitDms(longitude);

    latitudeDegrees_->setValue(lat.degrees);
    latitudeMinutes_->setValue(lat.minutes);
    latitudeSeconds_->setValue(lat.seconds);
    latitudeHemisphere_->setCurrentIndex(lat.positive ? 0 : 1);

    longitudeDegrees_->setValue(lon.degrees);
    longitudeMinutes_->setValue(lon.minutes);
    longitudeSeconds_->setValue(lon.seconds);
    longitudeHemisphere_->setCurrentIndex(lon.positive ? 0 : 1);
    updatingCoordinates_ = false;
}

double BirthDataDialog::latitudeFromEditors() const {
    return jyotish::dmsToDecimal(latitudeDegrees_->value(), latitudeMinutes_->value(),
                                 latitudeSeconds_->value(),
                                 latitudeHemisphere_->currentData().toBool());
}

double BirthDataDialog::longitudeFromEditors() const {
    return jyotish::dmsToDecimal(longitudeDegrees_->value(), longitudeMinutes_->value(),
                                 longitudeSeconds_->value(),
                                 longitudeHemisphere_->currentData().toBool());
}

void BirthDataDialog::onCoordinatesChanged() {
    if (updatingCoordinates_) return;
    // 手工改过坐标后，先前选中地名的时区已不适用：改按经度估算（或用户勾选的手动时区）。
    if (!timezoneId_.isEmpty()) {
        timezoneId_.clear();
        placeNote_->setText(I18n::tr("已手工修改经纬度，地名对应的时区不再套用；"
                            "如需精确时区，请重新从列表选城市或勾选「手动指定」。"));
    }
    refreshTimezone();
}

void BirthDataDialog::onDateTimeChanged() { refreshTimezone(); }

void BirthDataDialog::onManualTimezoneToggled(bool manual) {
    timezoneSpin_->setEnabled(manual);
    if (manual) timezoneSpin_->setValue(offsetHours_);
    refreshTimezone();
}

void BirthDataDialog::onDaylightSavingToggled(bool checked) {
    // 用户（或程序）显式改动过夏令时开关，之后不再被时区库自动检测结果覆盖。
    daylightManuallySet_ = true;
    Q_UNUSED(checked);
    refreshTimezone();
}

void BirthDataDialog::refreshTimezone() {
    bool dstFromZone = false;
    if (manualTimezone_->isChecked()) {
        // 手动时区填写的是标准时偏移，夏令时由独立勾选框叠加。
        offsetHours_ = timezoneSpin_->value();
    } else {
        QTimeZone zone;
        if (!timezoneId_.isEmpty()) zone = QTimeZone(timezoneId_.toUtf8());
        if (zone.isValid()) {
            const QDateTime local(dateEdit_->date(), timeEdit_->time(), zone);
            // 用标准时偏移（不含夏令时），再由勾选框显式决定是否 +1 小时。
            // 注意：Qt 的时区库未必识别历史夏令时（如中国 1986-1991），所以不依赖
            // offsetFromUtc() 的自动结果作为唯一依据。
            offsetHours_ = zone.standardTimeOffset(local) / 3600.0;
            dstFromZone = zone.isDaylightTime(local);
        } else {
            // 没有地名时按经度估算（每 15° 一小时），并提示用户可手动指定。
            offsetHours_ = std::round(longitudeFromEditors() / 15.0);
        }
        if (!timezoneSpin_->hasFocus()) timezoneSpin_->setValue(offsetHours_);
    }

    // 夏令时：优先保留用户/存档的显式选择；否则跟随时区库的自动检测。
    if (!daylightManuallySet_) {
        const bool blocked = daylightSaving_->blockSignals(true);
        daylightSaving_->setChecked(dstFromZone);
        daylightSaving_->blockSignals(blocked);
    }
    daylightNow_ = daylightSaving_->isChecked();

    const double effective = offsetHours_ + (daylightNow_ ? 1.0 : 0.0);
    const QString note = manualTimezone_->isChecked()
                             ? I18n::tr("手动指定")
                             : (timezoneId_.isEmpty()
                                    ? I18n::tr("未选地名，按经度估算，可在下方手动指定")
                                    : timezoneId_);
    updateTimezoneLabel(static_cast<int>(std::lround(effective * 3600.0)), daylightNow_, note);
}

void BirthDataDialog::updateTimezoneLabel(int offsetSeconds, bool daylight, const QString& note) {
    QString text = QString("%1　%2").arg(formatOffset(offsetSeconds), note);
    if (daylight) text += I18n::tr("　（当地夏令时）");
    timezoneLabel_->setText(text);
}

void BirthDataDialog::accept() {
    const double latitude = latitudeFromEditors();
    const double longitude = longitudeFromEditors();
    if (std::fabs(latitude) > 90.0 || std::fabs(longitude) > 180.0) {
        QMessageBox::warning(this, I18n::tr("坐标超出范围"), I18n::tr("纬度需在 ±90°、经度需在 ±180° 之内。"));
        return;
    }
    if (std::fabs(offsetHours_) > 14.0) {
        QMessageBox::warning(this, I18n::tr("时区超出范围"), I18n::tr("时区偏移需在 -12 至 +14 小时之间。"));
        return;
    }
    // 输入框里的文字就是地名：无论是从列表选的还是手打的，都原样带走。
    const QString typed = placeEdit_->text().trimmed();
    if (placeLabel_.isEmpty() || typed != placeLabel_) placeLabel_ = typed;
    QDialog::accept();
}

jyotish::BirthData BirthDataDialog::result() const {
    jyotish::BirthData data;
    const QDate date = dateEdit_->date();
    const QTime time = timeEdit_->time();
    data.year = date.year();
    data.month = date.month();
    data.day = date.day();
    data.hour = time.hour();
    data.minute = time.minute();
    data.second = time.second();
    data.latitude = latitudeFromEditors();
    data.longitude = longitudeFromEditors();
    data.timezoneHours = offsetHours_;  // 标准时偏移，不含夏令时
    data.daylightSaving = daylightSaving_->isChecked();
    data.place = placeEdit_->text().trimmed().toStdString();
    data.ayanamsa = static_cast<jyotish::Ayanamsa>(ayanamsaCombo_->currentData().toInt());
    return data;
}
