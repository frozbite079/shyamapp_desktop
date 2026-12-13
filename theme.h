#pragma once

#include <QString>

/// Black-and-white application style sheet (sidebar, cards, tables, inputs).
inline QString appStyleSheet()
{
    return QStringLiteral(R"(
QWidget { color: #111111; font-size: 13px; }
QMainWindow, QDialog, #content, QMessageBox { background: #ffffff; }
QToolTip { background: #111111; color: #ffffff; border: none; padding: 4px 8px; }

#sidebar { background: #0a0a0a; }
#sidebar QLabel { background: transparent; }
#brand { color: #ffffff; font-size: 22px; font-weight: 700; letter-spacing: 3px; }
#brandSub { color: #7a7a7a; font-size: 11px; letter-spacing: 1px; }
#sideSection { color: #5f5f5f; font-size: 10px; font-weight: 600; letter-spacing: 2px; }
#sidebar QPushButton {
    background: transparent; color: #c4c4c4; border: none; border-radius: 8px;
    text-align: left; padding: 10px 14px; font-size: 13px;
}
#sidebar QPushButton:hover { background: #1c1c1c; color: #ffffff; }
#sidebar QPushButton:disabled { color: #4a4a4a; }
#sidebar QPushButton:checked { background: #ffffff; color: #000000; font-weight: 700; }
#sidebar QPushButton#primarySide { background: #ffffff; color: #000000; font-weight: 700; text-align: center; }
#sidebar QPushButton#primarySide:hover { background: #e6e6e6; }
#sidebar QPushButton#sideToggle { text-align: center; padding: 0; font-size: 18px; color: #ffffff; }
#sidebar QPushButton#sideToggle:hover { background: #1c1c1c; }
#sidebar[collapsed="true"] QPushButton { text-align: center; padding: 10px 0; font-size: 16px; }
#sideFooter { color: #6a6a6a; font-size: 11px; }

#pageTitle { font-size: 26px; font-weight: 700; color: #000000; }
#pageSub { color: #777777; }

#card, #cardDark { border: 1px solid #e3e3e3; border-radius: 14px; background: #ffffff; }
#cardDark { background: #0a0a0a; border: 1px solid #0a0a0a; }
#card QLabel, #cardDark QLabel { background: transparent; border: none; }
#cardValue { font-size: 34px; font-weight: 700; color: #000000; }
#cardLabel { color: #777777; }
#cardDark #cardValue { color: #ffffff; }
#cardDark #cardLabel { color: #a0a0a0; }

QGroupBox {
    border: 1px solid #e3e3e3; border-radius: 14px; margin-top: 16px; padding: 14px 10px 10px 10px;
    font-weight: 700;
}
QGroupBox::title { subcontrol-origin: margin; left: 16px; padding: 0 6px; background: #ffffff; }

QTableView {
    background: #ffffff; alternate-background-color: #f7f7f7; border: 1px solid #e3e3e3;
    border-radius: 10px; gridline-color: transparent; selection-background-color: #000000;
    selection-color: #ffffff; outline: 0;
}
QTableView::item { padding: 6px 8px; border: none; }
QHeaderView::section {
    background: #ffffff; color: #555555; border: none; border-bottom: 1px solid #dcdcdc;
    padding: 9px 8px; font-weight: 700;
}
QTableCornerButton::section { background: #ffffff; border: none; }

QLineEdit, QComboBox, QPlainTextEdit, QDateTimeEdit {
    background: #ffffff; border: 1px solid #cfcfcf; border-radius: 8px; padding: 7px 10px;
    selection-background-color: #000000; selection-color: #ffffff;
}
QLineEdit:focus, QComboBox:focus, QPlainTextEdit:focus, QDateTimeEdit:focus { border: 1px solid #000000; }
QComboBox::drop-down { border: none; width: 24px; }
QComboBox QAbstractItemView {
    background: #ffffff; border: 1px solid #cfcfcf; selection-background-color: #000000;
    selection-color: #ffffff; outline: 0;
}
QPlainTextEdit:disabled, QLineEdit:disabled { background: #f3f3f3; color: #999999; }

QPushButton {
    background: #ffffff; color: #000000; border: 1px solid #000000; border-radius: 8px; padding: 7px 16px;
}
QPushButton:hover { background: #f0f0f0; }
QPushButton:pressed { background: #dddddd; }
QPushButton:default { background: #000000; color: #ffffff; }
QPushButton:default:hover { background: #2a2a2a; }
QPushButton:disabled { color: #aaaaaa; border-color: #dddddd; background: #ffffff; }

QCheckBox::indicator { width: 16px; height: 16px; border: 1px solid #000000; border-radius: 4px; background: #ffffff; }
QCheckBox::indicator:checked { background: #000000; }

QMenu { background: #ffffff; border: 1px solid #d6d6d6; border-radius: 8px; padding: 6px; }
QMenu::item { padding: 7px 22px; border-radius: 5px; }
QMenu::item:selected { background: #000000; color: #ffffff; }
QMenu::item:disabled { color: #aaaaaa; }
QMenu::separator { height: 1px; background: #e6e6e6; margin: 5px 8px; }

QStatusBar { background: #fafafa; color: #666666; border-top: 1px solid #e3e3e3; }
QStatusBar::item { border: none; }

QScrollBar:vertical { background: transparent; width: 10px; margin: 2px; }
QScrollBar::handle:vertical { background: #c8c8c8; border-radius: 4px; min-height: 30px; }
QScrollBar::handle:vertical:hover { background: #8f8f8f; }
QScrollBar:horizontal { background: transparent; height: 10px; margin: 2px; }
QScrollBar::handle:horizontal { background: #c8c8c8; border-radius: 4px; min-width: 30px; }
QScrollBar::add-line, QScrollBar::sub-line { width: 0; height: 0; }
QScrollBar::add-page, QScrollBar::sub-page { background: transparent; }

#banner { background: #111111; color: #ffffff; border-radius: 8px; padding: 10px 14px; }
)");
}
