#include "ThemeManager.h"

#include <QSettings>
#include <QStringList>

namespace {

struct Palette
{
    QString background, text;
    QString brand, subtitle;
    QString infoBg, infoText, infoBorder;
    QString successBg, successText, successBorder;
    QString errorBg, errorText, errorBorder;
    QString panelBg, panelBorder;
    QString sectionTitle, hint;
    QString inputBg, inputBorder, inputFocus;
    QString previewBg, previewBorder, previewText;
    QString resultBg, resultText;
    QString primary, primaryHover, primaryText;
    QString secondary, secondaryHover, secondaryText;
    QString disabledBg, disabledText;
    // Sidebar
    QString sidebarBg, sidebarBorder;
    QString navBtnFg, navBtnHoverBg, navBtnHoverFg;
    QString navBtnActiveBg, navBtnActiveFg;
    QString sideSection;
    QString tagline;
    QString contentBg;
    QString pageTitle, pageSubtitle;
    QString divider;
};

const Palette &lightPalette()
{
    static const Palette p = {
        "#f3f6fb", "#172033",
        "#173b72", "#71809a",
        "#e7effb", "#244d83", "#d5e2f5",
        "#e7f6ed", "#17653a", "#c9ead5",
        "#fff1f0", "#a3322b", "#f3d0cd",
        "#ffffff", "#e2e8f0",
        "#173b72", "#758198",
        "#f8faff", "#cbd7e8", "#3478d4",
        "#f8faff", "#cbd7e8", "#8491a6",
        "#edf4ff", "#173b72",
        "#2463b5", "#194f96", "#ffffff",
        "#e9f0fa", "#dce8f8", "#244d83",
        "#e5e7eb", "#9ca3af",
        // sidebar
        "#1a2a4a", "#2d3e5e",
        "#9db8df", "#243a60", "#c8daff",
        "#2463b5", "#ffffff",
        "#4a6fa5",
        "#8099bb",
        "#f3f6fb",
        "#173b72", "#758198",
        "#2d3e5e"
    };
    return p;
}

const Palette &darkPalette()
{
    static const Palette p = {
        "#0e1420", "#e5ebf5",
        "#8db8ff", "#8b9ab3",
        "#16233a", "#9ec5ff", "#243a5c",
        "#12301f", "#7ee2a8", "#1f4d33",
        "#3a1717", "#ff9b94", "#5c2626",
        "#172133", "#26344d",
        "#8db8ff", "#93a1ba",
        "#0f1828", "#2f4264", "#5b9cff",
        "#0f1828", "#34476b", "#8a99b3",
        "#1b2b46", "#cfe2ff",
        "#3a7bd5", "#4f90ea", "#ffffff",
        "#22314b", "#2b3d5c", "#cfe0ff",
        "#232c3b", "#5f6b80",
        // sidebar
        "#0b1120", "#18283f",
        "#8099b8", "#1a2a40", "#b0ccf0",
        "#3a7bd5", "#ffffff",
        "#4a6080",
        "#5a7090",
        "#0e1420",
        "#8db8ff", "#8b9ab3",
        "#18283f"
    };
    return p;
}

const Palette &paletteFor(ThemeManager::Mode mode)
{
    return mode == ThemeManager::Mode::Dark ? darkPalette() : lightPalette();
}

} // namespace

QString ThemeManager::styleSheet(Mode mode)
{
    const Palette &p = paletteFor(mode);

    QString css = R"(
        QMainWindow, QWidget {
            background: @background@;
            color: @text@;
            font-family: "Segoe UI", "Arial", sans-serif;
        }
        QLabel {
            background: transparent;
        }

        /* ── Sidebar ──────────────────────────────── */
        QFrame#sidebar {
            background: @sidebarBg@;
            border-right: 1px solid @sidebarBorder@;
            border-radius: 0px;
        }
        QWidget#logoArea {
            background: transparent;
        }
        QLabel#brand {
            color: #ffffff;
            font-size: 22px;
            font-weight: 800;
            letter-spacing: 1px;
        }
        QLabel#tagline {
            color: @tagline@;
            font-size: 10px;
            font-weight: 500;
            letter-spacing: 1px;
        }
        QFrame#divider {
            background: @divider@;
            border: none;
        }
        QLabel#sideSection {
            color: @sideSection@;
            font-size: 9px;
            font-weight: 700;
            letter-spacing: 2px;
        }
        QPushButton#navButton {
            background: transparent;
            color: @navBtnFg@;
            border: none;
            border-radius: 0px;
            padding: 0px 20px;
            font-size: 13px;
            font-weight: 600;
            text-align: left;
        }
        QPushButton#navButton:hover {
            background: @navBtnHoverBg@;
            color: @navBtnHoverFg@;
        }
        QPushButton#navButton:checked {
            background: @navBtnActiveBg@;
            color: @navBtnActiveFg@;
            border-left: 3px solid @navBtnActiveFg@;
        }
        QPushButton#themeToggle {
            background: transparent;
            color: @navBtnFg@;
            border: none;
            border-radius: 0px;
            padding: 0px 20px;
            font-size: 12px;
            font-weight: 600;
            text-align: left;
        }
        QPushButton#themeToggle:hover {
            background: @navBtnHoverBg@;
            color: @navBtnHoverFg@;
        }

        /* ── Content area ─────────────────────────── */
        QWidget#contentArea {
            background: @contentBg@;
        }
        QLabel#pageTitle {
            color: @pageTitle@;
            font-size: 24px;
            font-weight: 800;
            letter-spacing: 0.5px;
        }
        QLabel#pageSubtitle {
            color: @pageSubtitle@;
            font-size: 12px;
        }
        QLabel#bigNumber {
            color: @primary@;
            font-size: 52px;
            font-weight: 900;
            font-family: "Courier New", "Consolas", monospace;
            letter-spacing: 6px;
            background: @resultBg@;
            border: 2px solid @inputFocus@;
            border-radius: 14px;
            padding: 10px;
        }
        QPushButton#closePreviewBtn {
            background: #e53935;
            color: #ffffff;
            border: none;
            border-radius: 13px;
            font-size: 13px;
            font-weight: 900;
            padding: 0px;
        }
        QPushButton#closePreviewBtn:hover {
            background: #c62828;
        }
        QPushButton#cameraCancelBtn {
            background-color: #ef4444;
            color: #ffffff;
            border: none;
            border-radius: 6px;
            font-size: 16px;
            font-weight: 900;
            padding: 0px;
            margin: 0px;
        }
        QPushButton#cameraCancelBtn:hover {
            background-color: #dc2626;
        }
        QPushButton#cameraCancelBtn:pressed {
            background-color: #b91c1c;
        }

        QLabel#status {
            background: @infoBg@;
            color: @infoText@;
            border: 1px solid @infoBorder@;
            border-radius: 8px;
            padding: 8px 14px;
            font-size: 12px;
        }
        QFrame#panel {
            background: @panelBg@;
            border: 1px solid @panelBorder@;
            border-radius: 14px;
        }
        QLabel#sectionTitle {
            color: @sectionTitle@;
            font-size: 17px;
            font-weight: 700;
        }
        QLabel#hint {
            color: @hint@;
            font-size: 11px;
        }
        QLineEdit#numberInput {
            background: @inputBg@;
            color: @text@;
            border: 1.5px solid @inputBorder@;
            border-radius: 10px;
            padding: 12px 16px;
            font-size: 20px;
            letter-spacing: 4px;
        }
        QLineEdit#numberInput:focus {
            border: 2px solid @inputFocus@;
        }
        QLineEdit#compactInput {
            background: @inputBg@;
            color: @text@;
            border: 1.5px solid @inputBorder@;
            border-radius: 8px;
            padding: 4px 10px;
            font-size: 13px;
        }
        QLineEdit#compactInput:focus {
            border: 2px solid @inputFocus@;
        }
        QFrame#preview {
            background: @previewBg@;
            border: 1px dashed @previewBorder@;
            border-radius: 9px;
            color: @previewText@;
        }
        QLabel#result {
            color: @resultText@;
            background: @resultBg@;
            border-radius: 8px;
            padding: 12px 16px;
            font-weight: 700;
            font-size: 14px;
        }
        QPushButton {
            border: 0;
            border-radius: 10px;
            padding: 11px 18px;
            font-weight: 700;
            font-size: 13px;
        }
        QPushButton#primaryButton {
            background: @primary@;
            color: @primaryText@;
        }
        QPushButton#primaryButton:hover {
            background: @primaryHover@;
        }
        QPushButton#secondaryButton {
            background: @secondary@;
            color: @secondaryText@;
        }
        QPushButton#secondaryButton:hover {
            background: @secondaryHover@;
        }
        QPushButton#dangerButton {
            background: #e53935;
            color: #ffffff;
        }
        QPushButton#dangerButton:hover {
            background: #c62828;
        }
        QPushButton:disabled,
        QPushButton#primaryButton:disabled,
        QPushButton#secondaryButton:disabled,
        QPushButton#dangerButton:disabled {
            background: @disabledBg@;
            color: @disabledText@;
        }

        /* ── Tables & Headers ─────────────────────── */
        QTableWidget {
            background-color: @panelBg@;
            alternate-background-color: @inputBg@;
            color: @text@;
            gridline-color: @panelBorder@;
            border: 1px solid @panelBorder@;
            border-radius: 8px;
            selection-background-color: @primary@;
            selection-color: @primaryText@;
            font-size: 13px;
        }
        QHeaderView::section {
            background-color: @inputBg@;
            color: @pageTitle@;
            padding: 8px;
            font-weight: 700;
            border: 1px solid @panelBorder@;
            font-size: 12px;
        }

        /* ── ComboBox ─────────────────────────────── */
        QComboBox {
            background-color: @inputBg@;
            color: @text@;
            border: 1.5px solid @inputBorder@;
            border-radius: 8px;
            padding: 8px 12px;
            font-size: 13px;
            font-weight: 600;
        }
        QComboBox:focus {
            border: 2px solid @inputFocus@;
        }
        QComboBox QAbstractItemView {
            background-color: @panelBg@;
            color: @text@;
            border: 1px solid @panelBorder@;
            selection-background-color: @primary@;
            selection-color: @primaryText@;
            padding: 4px;
        }
    )";

    const QList<QPair<QString, QString>> values = {
        {"@background@", p.background}, {"@text@", p.text},
        {"@brand@", p.brand}, {"@subtitle@", p.subtitle},
        {"@infoBg@", p.infoBg}, {"@infoText@", p.infoText},
        {"@infoBorder@", p.infoBorder},
        {"@panelBg@", p.panelBg}, {"@panelBorder@", p.panelBorder},
        {"@sectionTitle@", p.sectionTitle}, {"@hint@", p.hint},
        {"@inputBg@", p.inputBg}, {"@inputBorder@", p.inputBorder},
        {"@inputFocus@", p.inputFocus},
        {"@previewBg@", p.previewBg}, {"@previewBorder@", p.previewBorder},
        {"@previewText@", p.previewText},
        {"@resultBg@", p.resultBg}, {"@resultText@", p.resultText},
        {"@primaryHover@", p.primaryHover}, {"@primaryText@", p.primaryText},
        {"@primary@", p.primary},
        {"@secondaryHover@", p.secondaryHover},
        {"@secondaryText@", p.secondaryText}, {"@secondary@", p.secondary},
        {"@disabledBg@", p.disabledBg}, {"@disabledText@", p.disabledText},
        // Sidebar
        {"@sidebarBg@", p.sidebarBg}, {"@sidebarBorder@", p.sidebarBorder},
        {"@navBtnFg@", p.navBtnFg},
        {"@navBtnHoverBg@", p.navBtnHoverBg}, {"@navBtnHoverFg@", p.navBtnHoverFg},
        {"@navBtnActiveBg@", p.navBtnActiveBg}, {"@navBtnActiveFg@", p.navBtnActiveFg},
        {"@sideSection@", p.sideSection},
        {"@tagline@", p.tagline},
        {"@contentBg@", p.contentBg},
        {"@pageTitle@", p.pageTitle}, {"@pageSubtitle@", p.pageSubtitle},
        {"@divider@", p.divider}
    };

    for (const auto &pair : values)
        css.replace(pair.first, pair.second);

    return css;
}

QString ThemeManager::statusStyle(Mode mode, StatusKind kind)
{
    const Palette &p = paletteFor(mode);

    QString bg, fg, border;
    switch (kind) {
    case StatusKind::Success:
        bg = p.successBg; fg = p.successText; border = p.successBorder;
        break;
    case StatusKind::Error:
        bg = p.errorBg; fg = p.errorText; border = p.errorBorder;
        break;
    case StatusKind::Info:
    default:
        bg = p.infoBg; fg = p.infoText; border = p.infoBorder;
        break;
    }

    return QString("background:%1;color:%2;border:1px solid %3;"
                   "border-radius:8px;padding:10px;")
        .arg(bg, fg, border);
}

ThemeManager::Mode ThemeManager::toggled(Mode mode)
{
    return mode == Mode::Dark ? Mode::Light : Mode::Dark;
}

ThemeManager::Mode ThemeManager::loadSavedMode()
{
    QSettings settings;
    return settings.value("ui/theme", "light").toString() == "dark"
               ? Mode::Dark
               : Mode::Light;
}

void ThemeManager::saveMode(Mode mode)
{
    QSettings settings;
    settings.setValue("ui/theme", mode == Mode::Dark ? "dark" : "light");
}
