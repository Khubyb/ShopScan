#ifndef THEMEMANAGER_H
#define THEMEMANAGER_H

#include <QString>

// Owns every color used by the application, for both Light and Dark mode.
// MainWindow only asks this class for a style sheet, so colors are never
// scattered around the UI code.
class ThemeManager
{
public:
    enum class Mode { Light, Dark };
    enum class StatusKind { Info, Success, Error };

    // Full application style sheet for the given mode.
    static QString styleSheet(Mode mode);

    // Style for the status message bar (blue = info, green = success, red = error).
    static QString statusStyle(Mode mode, StatusKind kind);

    // Returns the opposite mode.
    static Mode toggled(Mode mode);

    // Remembers the user's choice between program runs (uses QSettings).
    static Mode loadSavedMode();
    static void saveMode(Mode mode);
};

#endif // THEMEMANAGER_H
