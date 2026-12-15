#pragma once

#include <QString>

/// Application style sheet. Colours follow the mobile app's Material 3 scheme
/// (seed #3B5BDB): primary #4F5B92, container #DDE1FF, background #F5F7FB.
inline QString appStyleSheet()
{
    return QStringLiteral(R"(
QWidget { color: #1b2437; font-size: 13px; }
QMainWindow, QDialog, #content, QMessageBox { background: #f5f7fb; }
QDialog QLabel, QMessageBox QLabel { background: transparent; }
QToolTip { background: #1b2437; color: #ffffff; border: none; padding: 4px 8px; }

#sidebar { background: #ffffff; border-right: 1px solid #e6eaf2; }
#sidebar QLabel { background: transparent; }
#brand { color: #4f5b92; font-size: 22px; font-weight: 800; letter-spacing: 3px; }
#sidebar QLabel#logoTile { background: #f5f7fb; border: 1px solid #e6eaf2; border-radius: 12px; }
#brandSub { color: #8a93a8; font-size: 10px; letter-spacing: 1px; }
#sideSection { color: #8a93a8; font-size: 10px; font-weight: 600; letter-spacing: 2px; }
#sidebar QPushButton {
    background: transparent; color: #4a5368; border: none; border-radius: 14px;
    text-align: left; padding: 11px 14px; font-size: 13px; font-weight: 500;
}
#sidebar QPushButton:hover { background: #eef0fb; color: #374379; }
#sidebar QPushButton:disabled { color: #b4bacb; }
#sidebar QPushButton:checked { background: #dde1ff; color: #374379; font-weight: 700; }
#sidebar QPushButton#sideToggle { text-align: center; padding: 0; font-size: 18px; color: #4f5b92; }
#sidebar QPushButton#sideToggle:hover { background: #eef0fb; }
#sidebar[collapsed="true"] QPushButton { text-align: center; padding: 10px 0; font-size: 16px; }
#sideFooter { color: #8a93a8; font-size: 11px; }

#pageTitle { font-size: 26px; font-weight: 800; color: #1b2437; }
#pageSub { color: #6b7488; }

#card { border: 1px solid #e6eaf2; border-radius: 18px; background: #ffffff; }
#cardDark {
    border: none; border-radius: 18px;
    background: qlineargradient(x1:0, y1:0, x2:1, y2:1, stop:0 #4f5b92, stop:1 #5c7cfa);
}
#card QLabel, #cardDark QLabel { background: transparent; border: none; }
#cardValue { font-size: 34px; font-weight: 800; color: #1b2437; }
#cardLabel { color: #6b7488; }
#cardDark #cardValue { color: #ffffff; }
#cardDark #cardLabel { color: #e3e8ff; }

QGroupBox {
    background: #ffffff; border: 1px solid #e6eaf2; border-radius: 18px; margin-top: 16px;
    padding: 14px 10px 10px 10px; font-weight: 700;
}
QGroupBox::title { subcontrol-origin: margin; left: 16px; padding: 0 6px; background: #f5f7fb; color: #1b2437; }

QTableView {
    background: #ffffff; alternate-background-color: #f8f9fd; border: 1px solid #e6eaf2;
    border-radius: 14px; gridline-color: transparent; selection-background-color: #dde1ff;
    selection-color: #374379; outline: 0;
}
QTableView::item { padding: 6px 8px; border: none; }
QHeaderView::section {
    background: #ffffff; color: #6b7488; border: none; border-bottom: 1px solid #e6eaf2;
    padding: 10px 8px; font-weight: 700;
}
QTableCornerButton::section { background: #ffffff; border: none; }

QLineEdit, QComboBox, QPlainTextEdit, QDateTimeEdit {
    background: #ffffff; border: 1px solid #d9dfea; border-radius: 12px; padding: 8px 12px;
    selection-background-color: #4f5b92; selection-color: #ffffff;
}
QLineEdit:focus, QComboBox:focus, QPlainTextEdit:focus, QDateTimeEdit:focus { border: 2px solid #4f5b92; padding: 7px 11px; }
QComboBox::drop-down { border: none; width: 24px; }
QComboBox QAbstractItemView {
    background: #ffffff; border: 1px solid #d9dfea; selection-background-color: #dde1ff;
    selection-color: #374379; outline: 0;
}
QPlainTextEdit:disabled, QLineEdit:disabled { background: #eef0f6; color: #9aa2b5; }

QPushButton {
    background: #ffffff; color: #374379; border: 1px solid #d9dfea; border-radius: 12px;
    padding: 8px 18px; font-weight: 600;
}
QPushButton:hover { background: #eef0fb; border-color: #c3caf0; }
QPushButton:pressed { background: #dde1ff; }
QPushButton:default { background: #4f5b92; color: #ffffff; border: 1px solid #4f5b92; }
QPushButton:default:hover { background: #5f6ba3; }
QPushButton:default:pressed { background: #434e82; }
QPushButton:disabled { color: #b4bacb; border-color: #e6eaf2; background: #ffffff; }

QCheckBox::indicator { width: 16px; height: 16px; border: 1px solid #aeb6cc; border-radius: 5px; background: #ffffff; }
QCheckBox::indicator:checked { background: #4f5b92; border-color: #4f5b92; }

QMenu { background: #ffffff; border: 1px solid #e6eaf2; border-radius: 12px; padding: 6px; }
QMenu::item { padding: 7px 22px; border-radius: 8px; }
QMenu::item:selected { background: #dde1ff; color: #374379; }
QMenu::item:disabled { color: #b4bacb; }
QMenu::separator { height: 1px; background: #e6eaf2; margin: 5px 8px; }

QStatusBar { background: #ffffff; color: #6b7488; border-top: 1px solid #e6eaf2; }
QStatusBar::item { border: none; }

QScrollBar:vertical { background: transparent; width: 10px; margin: 2px; }
QScrollBar::handle:vertical { background: #ccd2e3; border-radius: 4px; min-height: 30px; }
QScrollBar::handle:vertical:hover { background: #9aa2bd; }
QScrollBar:horizontal { background: transparent; height: 10px; margin: 2px; }
QScrollBar::handle:horizontal { background: #ccd2e3; border-radius: 4px; min-width: 30px; }
QScrollBar::add-line, QScrollBar::sub-line { width: 0; height: 0; }
QScrollBar::add-page, QScrollBar::sub-page { background: transparent; }

#banner { background: #dde1ff; color: #374379; border-radius: 12px; padding: 10px 14px; }
)");
}
