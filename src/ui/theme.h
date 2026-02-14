#pragma once
#include <QColor>

namespace gpuops::theme {

// Layout constants
constexpr int CARD_ROUNDING = 8;
constexpr int CARD_PADDING = 12;
constexpr int SECTION_SPACING = 16;
constexpr int CHART_HEIGHT = 180;

// Fixed colors
inline QColor colorCpu()     { return QColor(59, 130, 246); }   // #3b82f6
inline QColor colorMemory()  { return QColor(168, 85, 247); }   // #a855f7
inline QColor colorDisk()    { return QColor(234, 211, 5); }    // #ead305
inline QColor colorNetwork() { return QColor(20, 184, 166); }   // #14b8a6

inline QColor colorGreen()   { return QColor(34, 197, 94); }    // #22c55e
inline QColor colorYellow()  { return QColor(234, 211, 5); }    // #ead305
inline QColor colorOrange()  { return QColor(249, 115, 22); }   // #f97316
inline QColor colorRed()     { return QColor(239, 68, 68); }    // #ef4444
inline QColor colorPurple()  { return QColor(168, 85, 247); }   // #a855f7
inline QColor colorPink()    { return QColor(236, 72, 153); }   // #ec4899
inline QColor colorTeal()    { return QColor(20, 184, 166); }   // #14b8a6
inline QColor colorBlue()    { return QColor(59, 130, 246); }   // #3b82f6

// Gradient functions
inline QColor utilizationColor(double percent) {
    if (percent >= 90.0) return colorRed();
    if (percent >= 70.0) return colorOrange();
    if (percent >= 40.0) return colorYellow();
    return colorGreen();
}

inline QColor temperatureColor(double celsius) {
    if (celsius >= 90.0) return colorRed();
    if (celsius >= 75.0) return colorOrange();
    if (celsius >= 60.0) return colorYellow();
    return colorGreen();
}

inline QColor severityColor(int severity) {
    // 0=Info, 1=Warning, 2=Critical
    switch (severity) {
        case 0: return colorBlue();
        case 1: return colorOrange();
        case 2: return colorRed();
        default: return QColor(128, 128, 128);
    }
}

inline QColor gpuSeriesColor(int index) {
    static const QColor colors[] = {
        colorBlue(), colorGreen(), colorPurple(),
        colorOrange(), colorPink(), colorTeal()
    };
    return colors[index % 6];
}

// Dark theme palette
inline QColor bgPrimary()   { return QColor(24, 24, 27); }     // zinc-900
inline QColor bgSecondary() { return QColor(39, 39, 42); }     // zinc-800
inline QColor bgCard()      { return QColor(39, 39, 42); }     // zinc-800
inline QColor bgHover()     { return QColor(52, 52, 56); }     // zinc-700
inline QColor textPrimary() { return QColor(244, 244, 245); }  // zinc-100
inline QColor textMuted()   { return QColor(161, 161, 170); }  // zinc-400
inline QColor border()      { return QColor(63, 63, 70); }     // zinc-700

} // namespace gpuops::theme
