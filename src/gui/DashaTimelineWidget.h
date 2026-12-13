#pragma once

#include <QRect>
#include <QString>
#include <QWidget>
#include <vector>

#include "core/DashaTimeline.h"

// Vimshottari 大运时间轴。
// 上层一条 120 年的大运带（9 段），下层为选中大运的 9 段小运；
// 顶部为十年刻度，红色竖线标记参考日期。点击大运可切换下方小运。
class DashaTimelineWidget : public QWidget {
    Q_OBJECT

public:
    explicit DashaTimelineWidget(QWidget* parent = nullptr);

    void setReport(const jyotish::DashaTimelineReport& report);
    void setSelectedMahadasha(int index);
    int selectedMahadasha() const { return selected_; }

signals:
    void mahadashaSelected(int index);

protected:
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void leaveEvent(QEvent* event) override;

private:
    struct Segment {
        QRect rect;
        int index = 0;  // 在大运或小运数组中的下标
        int level = 1;  // 1 = 大运，2 = 小运
    };

    void layoutSegments();
    double xForJd(double jd) const;
    int segmentAt(const QPoint& point) const;
    QString dateText(double jd) const;
    QString titleText(jyotish::Planet lord) const;
    QString segmentTooltip(const Segment& segment) const;

    jyotish::DashaTimelineReport report_;
    bool hasReport_ = false;
    int selected_ = 0;
    double viewStart_ = 0.0;
    double viewEnd_ = 0.0;
    std::vector<Segment> segments_;
};
