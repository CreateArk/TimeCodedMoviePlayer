// SPDX-FileCopyrightText: 2026 CreateArk
// SPDX-License-Identifier: LGPL-3.0-or-later

#pragma once

#include <QString>

#include <cmath>

namespace Timecode {

// Formats a timestamp (in seconds) as an SMPTE timecode "HH:MM:SS:FF".
// - 29.97 / 59.94 fps use drop-frame timecode ("HH:MM:SS;FF"),
// - other fractional rates (e.g. 23.976) use non-drop-frame timecode with nominal frame rate,
// - if frame rate is unknown, "HH:MM:SS.mmm" is returned.
inline QString fromSeconds(double seconds, double fps)
{
    if (!std::isfinite(seconds) || seconds < 0.0)
        seconds = 0.0;

    const auto pad = [](qint64 v, int w) {
        return QString::number(v).rightJustified(w, QLatin1Char('0'));
    };

    if (!std::isfinite(fps) || fps <= 0.0 || fps > 1000.0)
    {
        const qint64 ms = std::llround(seconds * 1000.0);
        return pad(ms / 3600000, 2) + QLatin1Char(':')
             + pad(ms / 60000 % 60, 2) + QLatin1Char(':')
             + pad(ms / 1000 % 60, 2) + QLatin1Char('.')
             + pad(ms % 1000, 3);
    }

    const qint64 nominal = std::max<qint64>(1, std::llround(fps));
    const bool isNtsc = std::fabs(fps - nominal * 1000.0 / 1001.0) < 0.005 && std::fabs(fps - nominal) > 0.005;
    const bool dropFrame = isNtsc && (nominal % 30 == 0);

    qint64 frame = std::llround(seconds * fps);

    if (dropFrame)
    {
        const qint64 dropFrames = nominal / 15; // 2 for 29.97, 4 for 59.94
        const qint64 framesPerMinute = nominal * 60 - dropFrames;
        const qint64 framesPer10Minutes = nominal * 600 - dropFrames * 9;

        const qint64 d = frame / framesPer10Minutes;
        const qint64 m = frame % framesPer10Minutes;
        frame += dropFrames * 9 * d;
        if (m > dropFrames)
            frame += dropFrames * ((m - dropFrames) / framesPerMinute);
    }

    const qint64 ff = frame % nominal;
    const qint64 totalSeconds = frame / nominal;

    return pad(totalSeconds / 3600, 2) + QLatin1Char(':')
         + pad(totalSeconds / 60 % 60, 2) + QLatin1Char(':')
         + pad(totalSeconds % 60, 2) + QLatin1Char(dropFrame ? ';' : ':')
         + pad(ff, nominal > 100 ? 3 : 2);
}

}
