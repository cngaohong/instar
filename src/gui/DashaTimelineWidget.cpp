#include "DashaTimelineWidget.h"

#include <QFont>
#include <QFontMetricsF>
#include <QMouseEvent>
#include <QPainter>
#include <QPen>
#include <QToolTip>

#include "I18n.h"
#include "core/DateTimeUtils.h"

namespace {

constexpr int kLeftMargin = 8;
constexpr int kRightMargin = 8;
constexpr int kRulerHeight = 22;
constexpr int kBar1Top = 26;
constexpr int kBar1Height = 46;
constexpr int kBar2Top = 80;
constexpr int kBar2Height = 34;
constexpr int kBottomHint = 22;

QString fullName(jyotish::Planet lord) {
    switch (lord) {
        case jyotish::Planet::Sun: return I18n::tr("太阳");
        case jyotish::Planet::Moon: return I18n::tr("月亮");
        case jyotish::Planet::Mercury: return I18n::tr("水星");
        case jyotish::Planet::Venus: return I18n::tr("金星");
        case jyotish::Planet::Mars: return I18n::tr("火星");
        case jyotish::Planet::Jupiter: return I18n::tr("木星");
        case jyotish::Planet::Saturn: return I18n::tr("土星");
        case jyotish::Planet::Rahu: return I18n::tr("罗睺");
        case jyotish::Planet::Ketu: return I18n::tr("计都");
        default: return "?";
    }
}

// 时间条上的行星缩写：中文用单字（日月火…），其它语言用两字母（Su/Mo/Ma…），
// 窄格子也放得下。
QString shortName(jyotish::Planet lord) {
    if (I18n::language() == I18n::Language::Chinese) {
        return QString::fromStdString(jyotish::DashaTimeline::shortLabel(lord));
    }
    switch (lord) {
        case jyotish::Planet::Sun: return "Su";
        case jyotish::Planet::Moon: return "Mo";
        case jyotish::Planet::Mercury: return "Me";
        case jyotish::Planet::Venus: return "Ve";
        case jyotish::Planet::Mars: return "Ma";
        case jyotish::Planet::Jupiter: return "Ju";
        case jyotish::Planet::Saturn: return "Sa";
        case jyotish::Planet::Rahu: return "Ra";
        case jyotish::Planet::Ketu: return "Ke";
        default: return "?";
    }
}

QColor tintFor(jyotish::Planet lord) {
    switch (lord) {
        case jyotish::Planet::Sun: return QColor(255, 224, 168);
        case jyotish::Planet::Moon: return QColor(227, 233, 245);
        case jyotish::Planet::Mars: return QColor(246, 201, 190);
        case jyotish::Planet::Mercury: return QColor(207, 232, 212);
        case jyotish::Planet::Jupiter: return QColor(251, 231, 174);
        case jyotish::Planet::Venus: return QColor(242, 211, 230);
        case jyotish::Planet::Saturn: return QColor(213, 215, 220);
        case jyotish::Planet::Rahu: return QColor(216, 215, 236);
        case jyotish::Planet::Ketu: return QColor(226, 214, 198);
        default: return QColor(235, 235, 235);
    }
}

}  // namespace

DashaTimelineWidget::DashaTimelineWidget(QWidget* parent) : QWidget(parent) {
    setMinimumHeight(kBar2Top + kBar2Height + kBottomHint + 6);
    setMouseTracking(true);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
}

void DashaTimelineWidget::setReport(const jyotish::DashaTimelineReport& report) {
    report_ = report;
    hasReport_ = !report_.mahadashas.empty();
    selected_ = 0;
    if (hasReport_) {
        viewStart_ = report_.anchorJulianDay;
        viewEnd_ = report_.mahadashas.back().endJulianDay;
        // 默认下钻到参考日期所处的大运。
        for (int i = 0; i < static_cast<int>(report_.mahadashas.size()); ++i) {
            if (report_.mahadashas[i].contains(report_.referenceJulianDay)) {
                selected_ = i;
                break;
            }
        }
    }
    update();
}

void DashaTimelineWidget::setSelectedMahadasha(int index) {
    if (!hasReport_) return;
    if (index < 0 || index >= static_cast<int>(report_.mahadashas.size())) return;
    selected_ = index;
    update();
}

double DashaTimelineWidget::xForJd(double jd) const {
    const double span = viewEnd_ - viewStart_;
    if (span <= 0.0) return kLeftMargin;
    const double usable = width() - kLeftMargin - kRightMargin;
    return kLeftMargin + (jd - viewStart_) / span * usable;
}

QString DashaTimelineWidget::dateText(double jd) const {
    int year = 0, month = 0, day = 0;
    jyotish::julianDayToGregorian(jd, year, month, day);
    return QString("%1-%2-%3")
        .arg(year)
        .arg(month, 2, 10, QChar('0'))
        .arg(day, 2, 10, QChar('0'));
}

QString DashaTimelineWidget::titleText(jyotish::Planet lord) const {
    // 中文「月亮大运」连写；拉丁文字之间要有空格，否则会拼成 MoonMahadasha。
    if (I18n::language() == I18n::Language::Chinese) return fullName(lord) + I18n::tr("大运");
    return fullName(lord) + " " + I18n::tr("大运");
}

void DashaTimelineWidget::layoutSegments() {
    segments_.clear();
    if (!hasReport_) return;

    const QRect bar1(kLeftMargin, kBar1Top, width() - kLeftMargin - kRightMargin, kBar1Height);
    for (int i = 0; i < static_cast<int>(report_.mahadashas.size()); ++i) {
        const auto& node = report_.mahadashas[i];
        const int x1 = qRound(xForJd(node.startJulianDay));
        const int x2 = qRound(xForJd(node.endJulianDay));
        Segment segment;
        segment.rect = QRect(x1, bar1.top(), qMax(1, x2 - x1), bar1.height());
        segment.index = i;
        segment.level = 1;
        segments_.push_back(segment);
    }

    const QRect bar2(kLeftMargin, kBar2Top, width() - kLeftMargin - kRightMargin, kBar2Height);
    if (selected_ >= 0 && selected_ < static_cast<int>(report_.mahadashas.size())) {
        const auto& antars = report_.mahadashas[selected_].children;
        for (int i = 0; i < static_cast<int>(antars.size()); ++i) {
            const int x1 = qRound(xForJd(antars[i].startJulianDay));
            const int x2 = qRound(xForJd(antars[i].endJulianDay));
            Segment segment;
            segment.rect = QRect(x1, bar2.top(), qMax(1, x2 - x1), bar2.height());
            segment.index = i;
            segment.level = 2;
            segments_.push_back(segment);
        }
    }
}

int DashaTimelineWidget::segmentAt(const QPoint& point) const {
    for (int i = static_cast<int>(segments_.size()) - 1; i >= 0; --i) {
        if (segments_[i].rect.contains(point)) return i;
    }
    return -1;
}

QString DashaTimelineWidget::segmentTooltip(const Segment& segment) const {
    if (segment.level == 1) {
        const auto& node = report_.mahadashas[segment.index];
        const QString years = QString::number(
            node.lengthDays() / jyotish::DashaTimeline::kJulianYear, 'f', 1);
        const QString childTitle = node.children.empty() ? QString("-")
                                                         : titleText(node.children.front().lord);
        const QString childEnd = node.children.empty() ? QString("-")
                                                       : dateText(node.children.back().endJulianDay);
        return QString("%1\n%2 → %3" + I18n::tr("（%4 年）"))
                   .arg(titleText(node.lord))
                   .arg(dateText(node.startJulianDay))
                   .arg(dateText(node.endJulianDay))
                   .arg(years)
               + "\n" + I18n::tr("自身中运：%1 → %2").arg(childTitle, childEnd);
    }
    if (selected_ < 0 || selected_ >= static_cast<int>(report_.mahadashas.size())) return QString();
    const auto& maha = report_.mahadashas[selected_];
    if (segment.index >= static_cast<int>(maha.children.size())) return QString();
    const auto& antars = maha.children;
    const auto& node = antars[segment.index];
    const QString years = QString::number(
        node.lengthDays() / jyotish::DashaTimeline::kJulianYear, 'f', 2);
    const QString antarLabel = QString(I18n::tr(" · 中运 %2")).arg(fullName(node.lord));
    return QString("%1" + antarLabel + "\n%2 → %3" + I18n::tr("（%4 年）"))
               .arg(titleText(maha.lord))
               .arg(dateText(node.startJulianDay))
               .arg(dateText(node.endJulianDay))
               .arg(years);
}

void DashaTimelineWidget::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.fillRect(rect(), palette().base());

    if (!hasReport_) {
        painter.setPen(QColor(120, 120, 120));
        painter.drawText(rect(), Qt::AlignCenter, I18n::tr("尚未计算大运"));
        return;
    }

    layoutSegments();

    QFont baseFont = font();
    QFont smallFont = baseFont;
    smallFont.setPointSizeF(qMax(7.0, baseFont.pointSizeF() - 2.0));
    QFont lordFont = baseFont;
    lordFont.setPointSizeF(baseFont.pointSizeF() + 1.0);
    lordFont.setBold(true);

    // 年份刻度：窗口变窄时自动把刻度从 10 年放大到 20/40 年，避免标签互相压叠。
    int startYear = 0, startMonth = 0, startDay = 0;
    jyotish::julianDayToGregorian(viewStart_, startYear, startMonth, startDay);
    painter.setFont(smallFont);
    painter.setPen(QColor(150, 150, 150));
    const double usableWidth = qMax(1.0, static_cast<double>(width() - kLeftMargin - kRightMargin));
    const double yearsShown = (viewEnd_ - viewStart_) / jyotish::DashaTimeline::kJulianYear;
    const double pixelsPerYear = usableWidth / qMax(1.0, yearsShown);
    int tickStep = 10;
    while (pixelsPerYear * tickStep < 52.0 && tickStep < 80) tickStep *= 2;
    const int firstTick = ((startYear / tickStep) + 1) * tickStep;
    for (int year = firstTick;; year += tickStep) {
        jyotish::BirthData mark;
        mark.year = year;
        mark.month = 1;
        mark.day = 1;
        mark.hour = 0;
        mark.timezoneHours = 0.0;
        const double jd = jyotish::localToJulianDayUT(mark);
        if (jd >= viewEnd_) break;
        if (jd <= viewStart_) continue;
        const int x = qRound(xForJd(jd));
        painter.drawLine(x, kBar1Top - 6, x, kBar1Top - 1);
        painter.drawText(QRect(x - 26, 2, 52, 14), Qt::AlignCenter, QString::number(year));
    }

    auto drawSegment = [&](const Segment& segment, const jyotish::DashaNode& node, bool current,
                           bool selected) {
        const QRect r = segment.rect.adjusted(0, 0, -1, 0);
        const QColor fill = tintFor(node.lord);
        painter.setBrush(fill);
        QPen pen(QColor(160, 160, 160), 1.0);
        if (selected) pen = QPen(QColor(70, 110, 170), 2.0);
        if (current) pen = QPen(QColor(180, 70, 50), 2.0);
        painter.setPen(pen);
        painter.drawRoundedRect(r, 3, 3);

        const QString shortText = shortName(node.lord);
        painter.setPen(QColor(45, 45, 45));
        if (segment.level == 1) {
            if (r.width() >= 26) {
                painter.setFont(lordFont);
                painter.drawText(r.adjusted(0, 2, 0, -14), Qt::AlignCenter, shortText);
            }
            if (r.width() >= 34) {
                painter.setFont(smallFont);
                painter.drawText(
                    r.adjusted(0, 0, 0, -4), Qt::AlignBottom | Qt::AlignHCenter,
                    QString::number(node.lengthDays() / jyotish::DashaTimeline::kJulianYear, 'f', 0) +
                        "y");
            }
        } else {
            if (r.width() >= 14) {
                painter.setFont(baseFont);
                painter.drawText(r, Qt::AlignCenter, shortText);
            }
        }
    };

    for (const auto& segment : segments_) {
        const bool current = segment.rect.left() <= qRound(xForJd(report_.referenceJulianDay)) &&
                             segment.rect.right() >= qRound(xForJd(report_.referenceJulianDay));
        if (segment.level == 1) {
            drawSegment(segment, report_.mahadashas[segment.index], current, segment.index == selected_);
        } else {
            const auto& antars = report_.mahadashas[selected_].children;
            if (segment.index < static_cast<int>(antars.size())) {
                drawSegment(segment, antars[segment.index], current, false);
            }
        }
    }

    // 参考日期标记。
    if (report_.referenceJulianDay >= viewStart_ && report_.referenceJulianDay <= viewEnd_) {
        const int x = qRound(xForJd(report_.referenceJulianDay));
        painter.setPen(QPen(QColor(190, 60, 45, 200), 1.0, Qt::DashLine));
        painter.drawLine(x, kBar1Top - 4, x, kBar2Top + kBar2Height + 2);
        painter.setBrush(QColor(190, 60, 45));
        painter.setPen(Qt::NoPen);
        QPolygon marker;
        marker << QPoint(x - 4, kBar1Top - 8) << QPoint(x + 4, kBar1Top - 8) << QPoint(x, kBar1Top - 2);
        painter.drawPolygon(marker);
    }

    // 底部说明。
    painter.setFont(smallFont);
    painter.setPen(QColor(130, 130, 130));
    const QRect hintRect(kLeftMargin, kBar2Top + kBar2Height + 2, width() - 2 * kLeftMargin,
                         kBottomHint);
    QString hint = I18n::tr("点击大运可切换下方中运 · 红框 = 参考日期所处周期　%1 → %2")
                       .arg(dateText(viewStart_))
                       .arg(dateText(viewEnd_));
    if (selected_ >= 0 && selected_ < static_cast<int>(report_.mahadashas.size())) {
        hint += I18n::tr("　查看：%1").arg(titleText(report_.mahadashas[selected_].lord));
    }
    painter.drawText(hintRect, Qt::AlignLeft | Qt::AlignVCenter, hint);

    painter.setPen(QColor(170, 55, 45));
    painter.drawText(hintRect, Qt::AlignRight | Qt::AlignVCenter,
                     I18n::tr("参考 %1").arg(dateText(report_.referenceJulianDay)));
}

void DashaTimelineWidget::mousePressEvent(QMouseEvent* event) {
    if (event->button() != Qt::LeftButton) {
        QWidget::mousePressEvent(event);
        return;
    }
    const int hit = segmentAt(event->pos());
    if (hit >= 0 && segments_[hit].level == 1) {
        const int index = segments_[hit].index;
        if (index != selected_) {
            selected_ = index;
            update();
            emit mahadashaSelected(index);
        }
    }
}

void DashaTimelineWidget::mouseMoveEvent(QMouseEvent* event) {
    const int hit = segmentAt(event->pos());
    if (hit >= 0) {
        const QString text = segmentTooltip(segments_[hit]);
        if (!text.isEmpty()) {
            QToolTip::showText(event->globalPosition().toPoint(), text, this);
            return;
        }
    }
    QToolTip::hideText();
}

void DashaTimelineWidget::leaveEvent(QEvent* event) {
    QToolTip::hideText();
    QWidget::leaveEvent(event);
}
