#include "Theme.h"

#include <QColor>
#include <QImage>
#include <QPainter>
#include <QPalette>
#include <QRandomGenerator>
#include <QRectF>
#include <QWidget>

#include <cmath>

QPixmap Theme::backgroundTile() {
    static QPixmap tile = [] {
        const int size = 256;
        QImage image(size, size, QImage::Format_ARGB32);

        // 天空蓝底：周期性微弱明暗模拟天空层次，首尾相接保证平铺无接缝。
        for (int y = 0; y < size; ++y) {
            const double wave = 5.0 * std::sin(2.0 * M_PI * y / size - M_PI / 2.0);
            const QColor sky(qRound(212 + wave * 0.6), qRound(231 + wave * 0.8),
                             qRound(247 + wave * 0.4));
            for (int x = 0; x < size; ++x) {
                image.setPixelColor(x, y, sky);
            }
        }

        QRandomGenerator rng(20261212u);
        QPainter painter(&image);
        painter.setRenderHint(QPainter::Antialiasing, true);
        painter.setPen(Qt::NoPen);

        // 松散砂粒：蓝灰为主，配少量高光砂与淡冷灰砂，不做密集噪点。
        auto scatter = [&](int count, int minAlpha, int alphaSpan, const QColor& color,
                           double maxRadius) {
            for (int i = 0; i < count; ++i) {
                const double x = rng.generateDouble() * size;
                const double y = rng.generateDouble() * size;
                const double radius = 0.4 + rng.generateDouble() * (maxRadius - 0.4);
                QColor grain = color;
                grain.setAlpha(minAlpha + rng.bounded(alphaSpan));
                painter.setBrush(grain);
                // 边缘颗粒补画到对侧，平铺时不会出现断裂。
                for (int dx = -size; dx <= size; dx += size) {
                    for (int dy = -size; dy <= size; dy += size) {
                        painter.drawEllipse(
                            QRectF(x + dx - radius, y + dy - radius, radius * 2, radius * 2));
                    }
                }
            }
        };

        scatter(200, 20, 34, QColor(95, 134, 171), 1.6);   // 蓝灰砂
        scatter(130, 24, 42, QColor(255, 255, 255), 1.5);  // 天空高光砂
        scatter(70, 14, 26, QColor(175, 199, 220), 1.3);   // 淡冷灰砂
        painter.end();
        return QPixmap::fromImage(image);
    }();
    return tile;
}

QBrush Theme::backgroundBrush() {
    static QBrush brush(backgroundTile());
    return brush;
}

void Theme::apply(QWidget* root) {
    if (!root) return;
    QPalette palette = root->palette();
    palette.setBrush(QPalette::Window, backgroundBrush());
    palette.setBrush(QPalette::Base, QBrush(QColor(243, 249, 255, 218)));
    palette.setBrush(QPalette::AlternateBase, QBrush(QColor(222, 238, 252, 198)));
    palette.setColor(QPalette::WindowText, QColor(35, 63, 89));
    palette.setColor(QPalette::Text, QColor(35, 63, 89));
    root->setPalette(palette);
    root->setAutoFillBackground(true);
    // 菜单、页签、表格、输入控件统一蓝色系，与主背景一致。
    root->setStyleSheet(
        "QMainWindow, QWidget#central { background-image: none; }"
        "QMenuBar, QMenu { background-color: #e1eefa; color: #24405a; }"
        "QMenuBar::item:selected, QMenu::item:selected { background-color: #c8def4; }"
        "QToolBar#mainToolBar { background: rgba(225,238,250,225); border: none; "
        "border-bottom: 1px solid #b3d0e9; spacing: 4px; padding: 3px 8px; }"
        "QToolBar#mainToolBar QToolButton { border: 1px solid transparent; border-radius: 4px; "
        "padding: 3px; background: transparent; }"
        "QToolBar#mainToolBar QToolButton:hover { background: #f4faff; border-color: #a5c6e3; }"
        "QToolBar#mainToolBar QToolButton:pressed { background: #c8def4; }"
        "QToolBar#mainToolBar::separator { background: #b3d0e9; width: 1px; margin: 4px 6px; }"
        "QTabWidget::pane { background: rgba(238,247,255,175); border: 1px solid #a5c6e3; }"
        "QTabBar::tab { background: #dbeafa; color: #3a5f82; padding: 5px 12px; "
        "border: 1px solid #b3d0e9; }"
        "QTabBar::tab:selected { background: #f6fbff; color: #24405a; }"
        "QTableWidget, QTreeWidget { background-color: rgba(247,252,255,215); "
        "alternate-background-color: rgba(229,242,253,190); color: #24405a; "
        "gridline-color: #bad4e9; }"
        "QHeaderView::section { background-color: #dbeafa; color: #3a5f82; "
        "border: 1px solid #b3d0e9; padding: 3px; }"
        "QPushButton { background-color: #e3f0fc; color: #2f5274; "
        "border: 1px solid #a5c6e3; padding: 4px 10px; border-radius: 3px; }"
        "QPushButton:hover { background-color: #f4faff; }"
        "QPushButton:checked { background-color: #c6dcf3; border: 1px solid #7faccd; "
        "color: #17334d; font-weight: bold; }"
        "QWidget#transitBar { background: rgba(240,248,255,160); "
        "border: 1px solid #b3d0e9; border-radius: 4px; }"
        "QSpinBox, QDateEdit, QComboBox, QLineEdit { background-color: rgba(247,252,255,228); "
        "color: #24405a; border: 1px solid #b3d0e9; padding: 2px; }"
        "QStatusBar { background-color: rgba(229,242,253,208); color: #3a5f82; }");
}
