#pragma once

#include <QObject>
#include <QString>

class QAction;
class QMenu;
class QWidget;

// 界面语言：中文 / 英文 / 梵文（天城体）。
// 采用「以原中文文案为键」的轻量方案：控件创建时写成中文，切换语言时统一遍历
// 窗口树，把 text / title / tabText / 表头等逐项替换；再次切回时按缓存的原文还原。
class I18n : public QObject {
public:
    enum class Language { Chinese = 0, English = 1, Sanskrit = 2 };

    static Language language();
    static void setLanguage(Language language);
    static QString tr(const QString& source);
    static QString languageName(Language language);

    // 地点显示名本地化：把"城市 · 中国（行政区）"在英文模式下转为
    // "City · China (admin)"（城市与行政区用拼音、国家英译）；中文模式原样返回。
    static QString placeLabel(const QString& chineseLabel);

    // 递归翻译一个窗口上的全部可见文案（菜单、标签、按钮、页签、表头等）。
    static void apply(QWidget* root);
    // 弹出式菜单不在窗口树里，显示前单独翻译。
    static void applyMenu(QMenu* menu);
    static void applyAction(QAction* action);

private:
    static QString translated(const QString& source, Language language);
    static Language& language_ref();
};
