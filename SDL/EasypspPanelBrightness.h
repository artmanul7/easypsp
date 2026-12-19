// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include <algorithm>
#include <fstream>
#include <string>

// The launcher restores the original backlight even after a crash. Zero also
// restores it immediately when the user returns to system brightness.
class PanelBrightness {
public:
    void Update(bool isTop, int percent, bool enabled, double now,
                const char *root = "/sys/class/backlight/") {
        int wanted = enabled && percent > 0 && percent <= 100 ? percent : 0;
        if (last == wanted && topPanel == isTop) return;
        if (now < retryAt) return;
        if (saved >= 0 && (!wanted || topPanel != isTop)) {
            if (!(std::ofstream(path + "brightness") << saved << std::flush)) {
                retryAt = now + 1;
                return;
            }
            saved = -1;
        }
        topPanel = isTop;
        if (wanted) {
            if (saved < 0) {
                path = std::string(root) + (topPanel ? "backlight1/" : "backlight0/");
                int current;
                if (!(std::ifstream(path + "max_brightness") >> maximum) || maximum <= 0 ||
                    !(std::ifstream(path + "brightness") >> current) || current < 0) {
                    retryAt = now + 1;
                    return;
                }
                saved = current;
            }
            const int level = std::max(1, maximum * wanted / 100);
            if (!(std::ofstream(path + "brightness") << level << std::flush)) {
                retryAt = now + 1;
                return;
            }
        }
        last = wanted;
    }
private:
    std::string path;
    int last = -1, saved = -1, maximum = 0;
    bool topPanel = false;
    double retryAt = 0;
};
