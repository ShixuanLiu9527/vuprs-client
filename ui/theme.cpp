#include "ui/theme.h"

QString vuprs::client::appStyleSheet()
{
    return QString::fromLatin1(R"(
QMainWindow, QWidget#appRoot {
    background: #e8edf4;
}

QWidget#tabPage, QWidget#settingsPage {
    background: transparent;
}

QScrollArea {
    background: transparent;
    border: none;
}

QScrollArea > QWidget > QWidget {
    background: transparent;
}

QFrame#panelCard, QFrame#surfaceCard {
    background: #ffffff;
    border: 1px solid #d8e1ec;
    border-radius: 9px;
}

QFrame#plotCard {
    background: #ffffff;
    border: 1px solid #d8e1ec;
    border-radius: 10px;
}

QFrame#panelAccent {
    background: #2f6fd0;
    border: none;
    border-radius: 2px;
}

QLabel {
    color: #334155;
    background: transparent;
}

QLabel#panelTitle {
    color: #1e293b;
    font-size: 13px;
    font-weight: 600;
}

QLabel[role="hint"] {
    color: #6b7a8f;
    font-size: 12px;
}

QToolButton#panelHelp {
    background: #eef4fb;
    color: #2f6fd0;
    border: 1px solid #b9cbe4;
    border-radius: 8px;
    font-size: 11px;
    font-weight: 600;
    padding: 0;
}

QToolButton#panelHelp:hover {
    background: #dce8fa;
    border-color: #8db3e2;
}

QLabel[role="status"] {
    color: #475569;
}

QLineEdit, QSpinBox, QDoubleSpinBox, QComboBox {
    background: #ffffff;
    color: #1e293b;
    border: 1px solid #ccd7e5;
    border-radius: 6px;
    padding: 3px 6px;
    min-height: 17px;
    selection-background-color: #2f6fd0;
    selection-color: #ffffff;
}

QLineEdit:focus, QSpinBox:focus, QDoubleSpinBox:focus, QComboBox:focus {
    border: 1px solid #2f6fd0;
}

QSpinBox, QDoubleSpinBox {
    padding-right: 19px;
}

QSpinBox::up-button, QDoubleSpinBox::up-button {
    subcontrol-origin: border;
    subcontrol-position: top right;
    width: 18px;
    background: #f4f7fb;
    border-left: 1px solid #ccd7e5;
    border-top-right-radius: 6px;
}

QSpinBox::down-button, QDoubleSpinBox::down-button {
    subcontrol-origin: border;
    subcontrol-position: bottom right;
    width: 18px;
    background: #f4f7fb;
    border-left: 1px solid #ccd7e5;
    border-top: 1px solid #e2e8f0;
    border-bottom-right-radius: 6px;
}

QSpinBox::up-button:hover, QDoubleSpinBox::up-button:hover,
QSpinBox::down-button:hover, QDoubleSpinBox::down-button:hover {
    background: #e8f0fb;
}

QSpinBox::up-arrow, QDoubleSpinBox::up-arrow {
    image: url(:/icons/spin_up.png);
    width: 8px;
    height: 8px;
}

QSpinBox::down-arrow, QDoubleSpinBox::down-arrow {
    image: url(:/icons/spin_down.png);
    width: 8px;
    height: 8px;
}

QLineEdit:disabled, QSpinBox:disabled, QDoubleSpinBox:disabled, QComboBox:disabled {
    background: #f4f7fb;
    color: #9aa8b8;
    border-color: #e1e7ef;
}

QComboBox {
    border-radius: 6px;
    padding-right: 24px;
}

QComboBox::drop-down {
    subcontrol-origin: border;
    subcontrol-position: top right;
    width: 20px;
    background: #f4f7fb;
    border: none;
    border-left: 1px solid #ccd7e5;
    border-top-right-radius: 6px;
    border-bottom-right-radius: 6px;
}

QComboBox::drop-down:hover {
    background: #e8f0fb;
}

QComboBox::down-arrow {
    image: url(:/icons/spin_down.png);
    width: 8px;
    height: 8px;
}

QComboBox QAbstractItemView {
    background: #ffffff;
    color: #1e293b;
    border: 1px solid #ccd7e5;
    border-radius: 6px;
    padding: 4px;
    selection-background-color: #e5effc;
    selection-color: #1e293b;
    outline: 0;
}

QPushButton {
    background: #ffffff;
    color: #2b3a4d;
    border: 1px solid #c9d5e3;
    border-radius: 6px;
    padding: 4px 10px;
    min-height: 16px;
}

QPushButton:hover {
    background: #f2f7fd;
    border-color: #8db3e2;
    color: #1d4ed8;
}

QPushButton:pressed {
    background: #e5eefb;
}

QPushButton:disabled {
    background: #f5f7fa;
    color: #a3afbd;
    border-color: #e1e7ef;
}

QPushButton[accent="true"] {
    background: #2f6fd0;
    border-color: #2f6fd0;
    color: #ffffff;
    font-weight: 600;
}

QPushButton[accent="true"]:hover {
    background: #255fb8;
    border-color: #255fb8;
    color: #ffffff;
}

QPushButton[accent="true"]:pressed {
    background: #1e4f9c;
    border-color: #1e4f9c;
}

QPushButton[accent="true"]:disabled {
    background: #b9cbe4;
    border-color: #b9cbe4;
    color: #f2f6fc;
}

QPushButton[compact="true"] {
    padding: 2px;
    min-height: 16px;
    font-weight: 600;
}

QCheckBox {
    color: #37475c;
    spacing: 6px;
}

QTabWidget::pane {
    background: #eef2f8;
    border: none;
    border-radius: 10px;
    top: -1px;
}

QTabBar {
    background: #eef2f8;
}

QTabBar::tab {
    background: transparent;
    color: #5a6a80;
    border: none;
    padding: 7px 14px;
    margin-right: 2px;
}

QTabBar::tab:selected {
    color: #1d4ed8;
    border-bottom: 2px solid #2f6fd0;
    font-weight: 600;
}

QTabBar::tab:hover {
    background: #e4ecf7;
    border-radius: 8px;
}

QTabBar::tab:selected:hover {
    background: #eef2f8;
    border-bottom: 2px solid #2f6fd0;
}

QPlainTextEdit {
    background: #ffffff;
    color: #263445;
    border: 1px solid #d8e1ec;
    border-radius: 9px;
    padding: 6px;
    selection-background-color: #cfe0f7;
}

QPlainTextEdit#logView {
    border: none;
    border-radius: 0;
    padding: 2px;
}

QSlider::groove:horizontal {
    height: 5px;
    background: #dbe4ef;
    border-radius: 2px;
}

QSlider::sub-page:horizontal {
    background: #2f6fd0;
    border-radius: 2px;
}

QSlider::handle:horizontal {
    width: 12px;
    height: 12px;
    margin: -4px 0;
    border-radius: 6px;
    background: #ffffff;
    border: 2px solid #2f6fd0;
}

QScrollBar:vertical {
    background: transparent;
    width: 8px;
    margin: 2px;
}

QScrollBar::handle:vertical {
    background: #c2cfdf;
    border-radius: 4px;
    min-height: 24px;
}

QScrollBar::handle:vertical:hover {
    background: #9db2ca;
}

QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical {
    height: 0;
}

QScrollBar::add-page:vertical, QScrollBar::sub-page:vertical {
    background: transparent;
}

QScrollBar:horizontal {
    background: transparent;
    height: 8px;
    margin: 2px;
}

QScrollBar::handle:horizontal {
    background: #c2cfdf;
    border-radius: 4px;
    min-width: 24px;
}

QScrollBar::handle:horizontal:hover {
    background: #9db2ca;
}

QScrollBar::add-line:horizontal, QScrollBar::sub-line:horizontal {
    width: 0;
}

QScrollBar::add-page:horizontal, QScrollBar::sub-page:horizontal {
    background: transparent;
}

QMenuBar {
    background: #ffffff;
    border-bottom: 1px solid #d8e1ec;
    padding: 2px 4px;
}

QMenuBar::item {
    background: transparent;
    color: #334155;
    border-radius: 6px;
    padding: 4px 10px;
    margin: 1px 2px;
}

QMenuBar::item:selected {
    background: #edf3fc;
    color: #1d4ed8;
}

QMenu {
    background: #ffffff;
    border: 1px solid #d8e1ec;
    border-radius: 8px;
    padding: 6px;
}

QMenu::item {
    color: #334155;
    border-radius: 6px;
    padding: 5px 20px 5px 12px;
}

QMenu::item:selected {
    background: #e8f0fc;
    color: #1d4ed8;
}

QMenu::separator {
    height: 1px;
    background: #e2e8f0;
    margin: 4px 8px;
}

QStatusBar {
    background: #eef2f7;
    color: #475569;
    border-top: 1px solid #d8e1ec;
}

QStatusBar::item {
    border: none;
}

QSplitter::handle {
    background: #d9e2ee;
}

QSplitter::handle:hover {
    background: #b9cbe0;
}

QDialog {
    background: #eef2f7;
}

QToolTip {
    background: #1e293b;
    color: #f8fafc;
    border: 1px solid #334155;
    padding: 2px 6px;
    font-size: 13px;
}
)");
}
