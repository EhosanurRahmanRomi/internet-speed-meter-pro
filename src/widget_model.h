#pragma once
#include <algorithm>
#include <cmath>

namespace np {
struct WidgetLayout {
    float width, height, inset, rowHeight, fieldWidth, columnGap, contentTop, graphY;
};
// Dimensions are logical pixels. Content always fits; requested dimensions can
// add space, but cannot crop the reading. Zero means fit to measured content.
inline WidgetLayout widgetLayout(float measuredFieldWidth, float textHeight, bool horizontal, bool graph,
                                 int padding, int border, int requestedWidth, int requestedHeight) {
    float inset = float(std::clamp(padding, 0, 24) + std::clamp(border, 0, 8));
    float rowHeight = std::ceil(std::max(1.f, textHeight));
    float gap = horizontal ? 10.f : 0.f;
    float minWidth = 2 * inset + measuredFieldWidth * (horizontal ? 2 : 1) + gap;
    float bodyHeight = rowHeight * (horizontal ? 1 : 2);
    float graphHeight = graph ? 28.f : 0.f;
    float minHeight = 2 * inset + bodyHeight + graphHeight;
    float width = std::ceil(std::max(minWidth, float(std::clamp(requestedWidth, 0, 1000))));
    float height = std::ceil(std::max(minHeight, float(std::clamp(requestedHeight, 0, 400))));
    return {width,
            height,
            inset,
            rowHeight,
            (width - 2 * inset - gap) / (horizontal ? 2 : 1),
            gap,
            inset + (height - minHeight) / 2,
            height - inset - graphHeight};
}
inline bool shouldShowDashboard(bool backgroundLaunch, bool requestDashboard, bool firstRun, bool startHidden,
                                bool trayAvailable, bool retryExpired) {
    if (backgroundLaunch)
        return !trayAvailable && retryExpired;
    return requestDashboard || firstRun || !startHidden || (!trayAvailable && retryExpired);
}
} // namespace np
