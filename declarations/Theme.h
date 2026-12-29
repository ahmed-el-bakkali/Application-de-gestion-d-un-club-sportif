#pragma once

#include <QString>

namespace Theme {

inline QString darkStyleSheet() {
    return QStringLiteral(R"(
        /* ===== Base Surfaces ===== */
        QWidget {
            background-color: #0b1220;
            color: #e2e8f0;
            font-family: "Segoe UI", Arial, sans-serif;
            font-size: 13px;
        }
        QMainWindow, QDialog {
            background-color: #0b1220;
        }
        QLabel {
            background: transparent;
            color: #e2e8f0;
        }

        /* ===== Sidebar ===== */
        QFrame#sidebar {
            background-color: #0f172a;
            border-right: 1px solid #1e293b;
        }
        QLabel#brandTitle {
            font-size: 19px;
            font-weight: 800;
            color: #f8fafc;
            letter-spacing: 0.4px;
        }
        QLabel#brandSubtitle {
            font-size: 11px;
            color: #64748b;
        }
        QFrame#userCard {
            background-color: #162033;
            border: 1px solid #243247;
            border-radius: 10px;
        }
        QLabel#avatarCircle {
            background-color: #2563eb;
            color: #ffffff;
            border-radius: 18px;
            font-size: 15px;
            font-weight: 700;
        }
        QLabel#userNameLabel {
            font-size: 13px;
            font-weight: 700;
            color: #f8fafc;
        }
        QLabel#roleBadge {
            border-radius: 8px;
            padding: 2px 8px;
            font-size: 10px;
            font-weight: 700;
            letter-spacing: 0.5px;
        }
        QPushButton.navBtn {
            background-color: transparent;
            color: #94a3b8;
            border: none;
            border-radius: 8px;
            padding: 10px 14px;
            text-align: left;
            font-weight: 600;
            font-size: 13px;
        }
        QPushButton.navBtn:hover {
            background-color: #1e293b;
            color: #f1f5f9;
        }
        QPushButton.navBtn[active="true"] {
            background-color: #1d4ed8;
            color: #ffffff;
        }
        QPushButton#btnLogout {
            background-color: rgba(239, 68, 68, 0.12);
            color: #f87171;
            border: 1px solid rgba(239, 68, 68, 0.3);
            border-radius: 8px;
            padding: 9px 14px;
            font-weight: 600;
            text-align: left;
        }
        QPushButton#btnLogout:hover {
            background-color: rgba(239, 68, 68, 0.25);
            color: #fca5a5;
        }

        /* ===== Cards & Containers ===== */
        QFrame#card, QFrame.statCard, QFrame#loginCard {
            background-color: #131d31;
            border: 1px solid #1e293b;
            border-radius: 12px;
        }
        QFrame#heroCard {
            background-color: qlineargradient(x1:0, y1:0, x2:1, y2:1,
                stop:0 #172554, stop:1 #0f172a);
            border: 1px solid #1e3a8a;
            border-radius: 12px;
        }
        QLabel#pageTitle {
            font-size: 22px;
            font-weight: 700;
            color: #f8fafc;
        }
        QLabel#pageSubtitle {
            font-size: 12px;
            color: #94a3b8;
        }
        QLabel.statTitle {
            font-size: 11px;
            font-weight: 600;
            color: #94a3b8;
            text-transform: uppercase;
        }
        QLabel.statValue {
            font-size: 24px;
            font-weight: 800;
            color: #f8fafc;
        }
        QLabel.sectionTitle {
            font-size: 14px;
            font-weight: 700;
            color: #f1f5f9;
        }
        QLabel#mutedLabel {
            color: #94a3b8;
            font-size: 12px;
        }
        QLabel#errorBanner {
            background-color: rgba(239, 68, 68, 0.14);
            color: #fca5a5;
            border: 1px solid rgba(239, 68, 68, 0.35);
            border-radius: 8px;
            padding: 8px 12px;
            font-size: 12px;
        }
        QLabel#okBanner {
            background-color: rgba(16, 185, 129, 0.14);
            color: #6ee7b7;
            border: 1px solid rgba(16, 185, 129, 0.35);
            border-radius: 8px;
            padding: 8px 12px;
            font-size: 12px;
        }

        /* ===== Inputs ===== */
        QLineEdit, QSpinBox, QDoubleSpinBox, QDateEdit, QTimeEdit, QComboBox, QTextEdit, QPlainTextEdit {
            background-color: #0f172a;
            color: #f1f5f9;
            border: 1px solid #334155;
            border-radius: 7px;
            padding: 7px 10px;
            selection-background-color: #2563eb;
            selection-color: #ffffff;
        }
        QLineEdit:focus, QSpinBox:focus, QDoubleSpinBox:focus, QDateEdit:focus,
        QTimeEdit:focus, QComboBox:focus, QTextEdit:focus, QPlainTextEdit:focus {
            border: 1px solid #3b82f6;
            background-color: #111c33;
        }
        QLineEdit:disabled, QSpinBox:disabled, QComboBox:disabled {
            background-color: #162033;
            color: #64748b;
            border-color: #1e293b;
        }
        QComboBox::drop-down {
            border: none;
            width: 24px;
        }
        QComboBox QAbstractItemView {
            background-color: #0f172a;
            color: #f1f5f9;
            border: 1px solid #334155;
            selection-background-color: #1d4ed8;
            selection-color: #ffffff;
            outline: none;
        }
        QCalendarWidget QWidget {
            background-color: #0f172a;
            color: #e2e8f0;
        }
        QCalendarWidget QAbstractItemView:enabled {
            background-color: #131d31;
            color: #f1f5f9;
            selection-background-color: #2563eb;
            selection-color: #ffffff;
        }

        /* ===== Buttons ===== */
        QPushButton {
            background-color: #1e293b;
            color: #e2e8f0;
            border: 1px solid #334155;
            border-radius: 7px;
            padding: 7px 14px;
            font-weight: 600;
        }
        QPushButton:hover {
            background-color: #273549;
            border-color: #475569;
        }
        QPushButton:pressed {
            background-color: #172033;
        }
        QPushButton:disabled {
            background-color: #162033;
            color: #475569;
            border-color: #1e293b;
        }
        QPushButton#primaryBtn {
            background-color: #2563eb;
            color: #ffffff;
            border: 1px solid #2563eb;
        }
        QPushButton#primaryBtn:hover {
            background-color: #3b82f6;
            border-color: #3b82f6;
        }
        QPushButton#primaryBtn:pressed {
            background-color: #1d4ed8;
        }
        QPushButton#successBtn {
            background-color: #059669;
            color: #ffffff;
            border: 1px solid #059669;
        }
        QPushButton#successBtn:hover {
            background-color: #10b981;
            border-color: #10b981;
        }
        QPushButton#dangerBtn {
            background-color: rgba(239, 68, 68, 0.14);
            color: #f87171;
            border: 1px solid rgba(239, 68, 68, 0.35);
        }
        QPushButton#dangerBtn:hover {
            background-color: rgba(239, 68, 68, 0.28);
            color: #fecaca;
        }

        /* ===== Tables ===== */
        QTableWidget {
            background-color: #131d31;
            alternate-background-color: #10192b;
            color: #e2e8f0;
            border: 1px solid #1e293b;
            border-radius: 10px;
            gridline-color: #1e293b;
            selection-background-color: #1e3a8a;
            selection-color: #f8fafc;
            outline: none;
        }
        QTableWidget::item {
            padding: 6px 10px;
            border-bottom: 1px solid #1e293b;
        }
        QTableWidget::item:hover {
            background-color: #1a2742;
        }
        QHeaderView::section {
            background-color: #0f172a;
            color: #94a3b8;
            border: none;
            border-bottom: 1px solid #243247;
            padding: 9px 10px;
            font-weight: 700;
            font-size: 11px;
            text-transform: uppercase;
        }

        /* ===== Tabs ===== */
        QTabWidget::pane {
            background-color: #131d31;
            border: 1px solid #1e293b;
            border-radius: 10px;
            top: -1px;
        }
        QTabBar::tab {
            background-color: #0f172a;
            color: #94a3b8;
            border: 1px solid #1e293b;
            padding: 8px 18px;
            margin-right: 4px;
            border-top-left-radius: 8px;
            border-top-right-radius: 8px;
            font-weight: 600;
        }
        QTabBar::tab:selected {
            background-color: #131d31;
            color: #60a5fa;
            border-bottom: 1px solid #131d31;
        }
        QTabBar::tab:hover:!selected {
            color: #e2e8f0;
            background-color: #162033;
        }

        /* ===== Progress Bar ===== */
        QProgressBar {
            background-color: #1e293b;
            border: none;
            border-radius: 6px;
            height: 10px;
            text-align: center;
            color: transparent;
        }
        QProgressBar::chunk {
            background-color: #10b981;
            border-radius: 6px;
        }

        /* ===== GroupBox / ScrollBars / StatusBar ===== */
        QGroupBox {
            background-color: #131d31;
            border: 1px solid #1e293b;
            border-radius: 10px;
            margin-top: 12px;
            padding: 14px 12px 12px 12px;
            font-weight: 700;
            color: #cbd5e1;
        }
        QGroupBox::title {
            subcontrol-origin: margin;
            left: 12px;
            padding: 0 6px;
            color: #60a5fa;
        }
        QScrollBar:vertical {
            background: #0b1220;
            width: 8px;
            border-radius: 4px;
        }
        QScrollBar::handle:vertical {
            background: #334155;
            border-radius: 4px;
            min-height: 24px;
        }
        QScrollBar::handle:vertical:hover {
            background: #475569;
        }
        QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical {
            height: 0px;
        }
        QScrollBar:horizontal {
            background: #0b1220;
            height: 8px;
            border-radius: 4px;
        }
        QScrollBar::handle:horizontal {
            background: #334155;
            border-radius: 4px;
            min-width: 24px;
        }
        QScrollBar::add-line:horizontal, QScrollBar::sub-line:horizontal {
            width: 0px;
        }
        QStatusBar {
            background-color: #0f172a;
            color: #94a3b8;
            border-top: 1px solid #1e293b;
            font-size: 12px;
        }
        QMessageBox {
            background-color: #131d31;
        }
        QToolTip {
            background-color: #1e293b;
            color: #f8fafc;
            border: 1px solid #334155;
            padding: 4px 8px;
        }
    )");
}

} // namespace Theme
