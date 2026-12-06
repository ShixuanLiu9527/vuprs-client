#include "ui/theme.h"

QString vuprs::client::appStyleSheet()
{
    return QString::fromLatin1(R"(
QMainWindow, QWidget#appRoot {
    background: #1b232c;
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
    background: #252f3a;
    border: 1px solid #37434f;
    border-radius: 9px;
}

QFrame#plotCard {
    background: #202932;
    border: 1px solid #34404c;
    border-radius: 10px;
}

QFrame#panelAccent {
    background: #5b7fa2;
    border: none;
    border-radius: 2px;
}

QLabel {
    color: #c9d5df;
    background: transparent;
}

QLabel#panelTitle {
    color: #e2eaf2;
    font-size: 13px;
    font-weight: 600;
}

QLabel[role="hint"] {
    color: #8e9dac;
    font-size: 12px;
}

QToolButton#panelHelp {
    background: #2b3540;
    color: #93b4d4;
    border: 1px solid #40505f;
    border-radius: 8px;
    font-size: 11px;
    font-weight: 600;
    padding: 0;
}

QToolButton#panelHelp:hover {
    background: #34414d;
    border-color: #5b7895;
}

QLabel[role="status"] {
    color: #aab7c3;
}

QLineEdit, QSpinBox, QDoubleSpinBox, QComboBox {
    background: #202932;
    color: #d6e0e9;
    border: 1px solid #3b4855;
    border-radius: 6px;
    padding: 3px 6px;
    min-height: 17px;
    selection-background-color: #577b9e;
    selection-color: #ffffff;
}

QLineEdit:focus, QSpinBox:focus, QDoubleSpinBox:focus, QComboBox:focus {
    border: 1px solid #6d91b3;
}

QSpinBox, QDoubleSpinBox {
    padding-right: 19px;
}

QSpinBox::up-button, QDoubleSpinBox::up-button {
    subcontrol-origin: border;
    subcontrol-position: top right;
    width: 18px;
    background: #2a3540;
    border-left: 1px solid #3b4855;
    border-top-right-radius: 6px;
}

QSpinBox::down-button, QDoubleSpinBox::down-button {
    subcontrol-origin: border;
    subcontrol-position: bottom right;
    width: 18px;
    background: #2a3540;
    border-left: 1px solid #3b4855;
    border-top: 1px solid #34404c;
    border-bottom-right-radius: 6px;
}

QSpinBox::up-button:hover, QDoubleSpinBox::up-button:hover,
QSpinBox::down-button:hover, QDoubleSpinBox::down-button:hover {
    background: #34414d;
}

QSpinBox::up-arrow, QDoubleSpinBox::up-arrow {
    image: url(:/icons/spin_up.svg);
    width: 8px;
    height: 8px;
}

QSpinBox::down-arrow, QDoubleSpinBox::down-arrow {
    image: url(:/icons/spin_down.svg);
    width: 8px;
    height: 8px;
}

QLineEdit:disabled, QSpinBox:disabled, QDoubleSpinBox:disabled, QComboBox:disabled {
    background: #252e37;
    color: #73808d;
    border-color: #303b46;
}

QComboBox {
    border-radius: 6px;
    padding-right: 24px;
}

QComboBox::drop-down {
    subcontrol-origin: border;
    subcontrol-position: top right;
    width: 20px;
    background: #2a3540;
    border: none;
    border-left: 1px solid #3b4855;
    border-top-right-radius: 6px;
    border-bottom-right-radius: 6px;
}

QComboBox::drop-down:hover {
    background: #34414d;
}

QComboBox::down-arrow {
    image: url(:/icons/spin_down.svg);
    width: 8px;
    height: 8px;
}

QComboBox QAbstractItemView {
    background: #252f3a;
    color: #d6e0e9;
    border: 1px solid #3b4855;
    border-radius: 6px;
    padding: 4px;
    selection-background-color: #34414d;
    selection-color: #e5eef6;
    outline: 0;
}

QPushButton {
    background: #2a3540;
    color: #d3dde6;
    border: 1px solid #3f4c59;
    border-radius: 6px;
    padding: 4px 10px;
    min-height: 16px;
}

QPushButton:hover {
    background: #34414d;
    border-color: #6c8aa6;
    color: #e8f0f7;
}

QPushButton:pressed {
    background: #26323d;
}

QPushButton:disabled {
    background: #252e37;
    color: #6f7c89;
    border-color: #303b46;
}

QPushButton[accent="true"] {
    background: #577b9e;
    border-color: #577b9e;
    color: #ffffff;
    font-weight: 600;
}

QPushButton[accent="true"]:hover {
    background: #6b91b3;
    border-color: #6b91b3;
    color: #ffffff;
}

QPushButton[accent="true"]:pressed {
    background: #46657f;
    border-color: #46657f;
}

QPushButton[accent="true"]:disabled {
    background: #3b4b59;
    border-color: #3b4b59;
    color: #8b99a7;
}

QPushButton[compact="true"] {
    padding: 2px;
    min-height: 16px;
    font-weight: 600;
}

QCheckBox {
    color: #c2cdd8;
    spacing: 6px;
}

QCheckBox::indicator {
    width: 14px;
    height: 14px;
    border: 1px solid #4a5a6a;
    border-radius: 3px;
    background: #202932;
}

QCheckBox::indicator:hover {
    border-color: #6d91b3;
}

QCheckBox::indicator:checked {
    background: #577b9e;
    border-color: #6d91b3;
    image: url(:/icons/check.svg);
}

QCheckBox::indicator:disabled {
    background: #252e37;
    border-color: #303b46;
}

QTabWidget::pane {
    background: #1b232c;
    border: none;
    border-radius: 10px;
    top: -1px;
}

QTabBar {
    background: #1b232c;
}

QTabBar::tab {
    background: transparent;
    color: #9fadbb;
    border: none;
    padding: 7px 14px;
    margin-right: 2px;
}

QTabBar::tab:selected {
    color: #d7e6f3;
    border-bottom: 2px solid #6d91b3;
    font-weight: 600;
}

QTabBar::tab:hover {
    background: #25303b;
    border-radius: 8px;
}

QTabBar::tab:selected:hover {
    background: #1b232c;
    border-bottom: 2px solid #6d91b3;
}

QPlainTextEdit {
    background: #1e2630;
    color: #c8d3dd;
    border: 1px solid #34414e;
    border-radius: 9px;
    padding: 6px;
    selection-background-color: #3d5873;
}

QPlainTextEdit#logView {
    border: none;
    border-radius: 0;
    padding: 2px;
}

QSlider::groove:horizontal {
    height: 5px;
    background: #34414e;
    border-radius: 2px;
}

QSlider::sub-page:horizontal {
    background: #5d7f9f;
    border-radius: 2px;
}

QSlider::handle:horizontal {
    width: 12px;
    height: 12px;
    margin: -4px 0;
    border-radius: 6px;
    background: #d8e2ea;
    border: 2px solid #5d7f9f;
}

QScrollBar:vertical {
    background: transparent;
    width: 8px;
    margin: 2px;
}

QScrollBar::handle:vertical {
    background: #465565;
    border-radius: 4px;
    min-height: 24px;
}

QScrollBar::handle:vertical:hover {
    background: #5c7083;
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
    background: #465565;
    border-radius: 4px;
    min-width: 24px;
}

QScrollBar::handle:horizontal:hover {
    background: #5c7083;
}

QScrollBar::add-line:horizontal, QScrollBar::sub-line:horizontal {
    width: 0;
}

QScrollBar::add-page:horizontal, QScrollBar::sub-page:horizontal {
    background: transparent;
}

QMenuBar {
    background: #252f3a;
    border-bottom: 1px solid #34414e;
    padding: 2px 4px;
}

QMenu {
    background: #252f3a;
    border: 1px solid #34414e;
    border-radius: 8px;
    padding: 6px;
}

QMenu::item {
    color: #c9d5df;
    border-radius: 6px;
    padding: 5px 20px 5px 12px;
}

QMenu::item:selected {
    background: #34414d;
    color: #e0edf8;
}

QMenu::separator {
    height: 1px;
    background: #34414e;
    margin: 4px 8px;
}

QStatusBar {
    background: #19212a;
    color: #a9b6c3;
    border-top: 1px solid #2e3944;
}

QStatusBar::item {
    border: none;
}

QSplitter::handle {
    background: #2e3944;
}

QSplitter::handle:hover {
    background: #46586a;
}

QDialog {
    background: #1b232c;
}

QToolTip {
    background: #10161d;
    color: #e5edf5;
    border: 1px solid #34414e;
    padding: 2px 6px;
    font-size: 13px;
}
)");
}
