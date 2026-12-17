#pragma once
#include <algorithm>
#include <cmath>

namespace np {
inline unsigned char opacityAlpha(int percent) {
    return static_cast<unsigned char>((std::clamp(percent, 0, 100) * 255 + 50) / 100);
}
struct WidgetLayout {
    float width, height, inset, rowHeight, fieldWidth, columnGap, rowGap, contentTop, graphY;
    bool clipped;
};
// Dimensions are physical screen pixels. Fit mode preserves content; exact mode
// uses requested dimensions. Zero means fit to measured content.
inline WidgetLayout widgetLayout(float measuredFieldWidth, float textHeight, bool horizontal, bool graph,
                                 int padding, int border, int requestedWidth, int requestedHeight,
                                 int fields = 2, bool exact = false, int columnGap = 10, int rowGap = 0) {
    float inset = float(std::clamp(padding, 0, 24) + std::clamp(border, 0, 8));
    float rowHeight = std::ceil(std::max(1.f, textHeight));
    int columns = horizontal ? fields : 1, rows = horizontal ? 1 : fields;
    float gap = horizontal ? float(std::clamp(columnGap, 0, 32)) : 0.f;
    float verticalGap = horizontal ? 0.f : float(std::clamp(rowGap, 0, 32));
    float minWidth = 2 * inset + measuredFieldWidth * columns + gap * (columns - 1);
    float bodyHeight = rowHeight * rows + verticalGap * (rows - 1);
    float graphHeight = graph ? 28.f : 0.f;
    float minHeight = 2 * inset + bodyHeight + graphHeight;
    float width = std::ceil(exact && requestedWidth ? float(std::clamp(requestedWidth, 1, 1400))
                                                      : std::max(minWidth, float(std::clamp(requestedWidth, 0, 1400))));
    float height = std::ceil(exact && requestedHeight ? float(std::clamp(requestedHeight, 1, 600))
                                                       : std::max(minHeight, float(std::clamp(requestedHeight, 0, 600))));
    // Keep padding and spacing inside exact dimensions. The renderer clips text;
    // it never changes the chosen font size to satisfy a small custom frame.
    inset = std::min({inset, (width - 1.f) / 2, (height - 1.f) / 2});
    gap = columns > 1 ? std::min(gap, std::max(0.f, (width - 2 * inset - columns) / (columns - 1))) : 0.f;
    const float usableHeight = height - 2 * inset;
    if (rows > 1) {
        verticalGap = std::min(verticalGap, std::max(0.f, (usableHeight - rowHeight * rows) / (rows - 1)));
        bodyHeight = rowHeight * rows + verticalGap * (rows - 1);
    }
    graphHeight = graph && usableHeight >= bodyHeight + 28.f ? 28.f : 0.f;
    return {width,
            height,
            inset,
            rowHeight,
            std::max(0.f, (width - 2 * inset - gap * (columns - 1)) / columns),
            gap,
            verticalGap,
            inset + std::max(0.f, (usableHeight - bodyHeight - graphHeight) / 2),
            height - inset - graphHeight,
            width < minWidth || height < minHeight};
}
inline bool shouldShowDashboard(bool backgroundLaunch, bool requestDashboard, bool firstRun, bool startHidden,
                                bool trayAvailable, bool retryExpired) {
    if (requestDashboard)
        return true;
    if (backgroundLaunch)
        return !trayAvailable && retryExpired;
    return firstRun || !startHidden || !trayAvailable;
}
} // namespace np
