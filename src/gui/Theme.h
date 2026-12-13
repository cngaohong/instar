#pragma once

#include <QBrush>
#include <QPixmap>

// 全局天空蓝背景：低密度、松散的砂粒纹理，带轻微天空明暗层次。
// 使用小尺寸纹理平铺，内存与绘制成本都很低。
class Theme {
public:
    static QPixmap backgroundTile();
    static QBrush backgroundBrush();
    static void apply(QWidget* root);
};
