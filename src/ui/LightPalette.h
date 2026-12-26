#pragma once

#include <QApplication>
#include <QIcon>
#include <QPalette>

namespace craftflow::ui {

// Use a light base even when a native Qt child paints its own viewport in Windows dark mode.
inline void installLightPalette() {
    QPalette palette;
    palette.setColor(QPalette::Window, QColor("#eef5ff"));
    palette.setColor(QPalette::Base, QColor("#ffffff"));
    palette.setColor(QPalette::AlternateBase, QColor("#f2f7ff"));
    palette.setColor(QPalette::Button, QColor("#f7faff"));
    palette.setColor(QPalette::ToolTipBase, QColor("#ffffff"));
    palette.setColor(QPalette::Highlight, QColor("#2e60e8"));
    palette.setColor(QPalette::HighlightedText, QColor("#ffffff"));
    palette.setColor(QPalette::PlaceholderText, QColor("#71849f"));
    for (auto role : {QPalette::Text, QPalette::WindowText, QPalette::ButtonText, QPalette::ToolTipText}) {
        palette.setColor(role, QColor("#182e4d"));
        palette.setColor(QPalette::Disabled, role, QColor("#8494ac"));
    }
    QApplication::setPalette(palette);
    QApplication::setWindowIcon(QIcon(QStringLiteral(":/ui/mark.svg")));
}

} // namespace craftflow::ui
