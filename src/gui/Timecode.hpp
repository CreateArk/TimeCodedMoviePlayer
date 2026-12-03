// SPDX-FileCopyrightText: 2026 CreateArk
// SPDX-License-Identifier: LGPL-3.0-or-later

#pragma once

#include <QRegularExpression>
#include <QStringList>
#include <QString>

#include <algorithm>
#include <cmath>

namespace Timecode {

struct FrameRate
{
    qint64 nominal = 0;    // e.g. 30 for 29.97 fps
    bool dropFrame = false; // 29.97 / 59.94 fps
    qint64 dropFrames = 0;  // frames dropped every minute (except every 10th minute)
};

inline bool isValidFps(double fps)
{
    return std::isfinite(fps) && fps > 0.0 && fps <= 1000.0;
}

inline FrameRate frameRate(double fps)
{
    FrameRate fr;
    fr.nominal = std::max<qint64>(1, std::llround(fps));
    const bool isNtsc = std::fabs(fps - fr.nominal * 1000.0 / 1001.0) < 0.005 && std::fabs(fps - fr.nominal) > 0.005;
    fr.dropFrame = isNtsc && (fr.nominal % 30 == 0);
    fr.dropFrames = fr.dropFrame ? fr.nominal / 15 : 0; // 2 for 29.97, 4 for 59.94
    return fr;
}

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

    if (!isValidFps(fps))
    {
        const qint64 ms = std::llround(seconds * 1000.0);
        return pad(ms / 3600000, 2) + QLatin1Char(':')
             + pad(ms / 60000 % 60, 2) + QLatin1Char(':')
             + pad(ms / 1000 % 60, 2) + QLatin1Char('.')
             + pad(ms % 1000, 3);
    }

    const FrameRate fr = frameRate(fps);

    qint64 frame = std::llround(seconds * fps);

    if (fr.dropFrame)
    {
        const qint64 framesPerMinute = fr.nominal * 60 - fr.dropFrames;
        const qint64 framesPer10Minutes = fr.nominal * 600 - fr.dropFrames * 9;

        const qint64 d = frame / framesPer10Minutes;
        const qint64 m = frame % framesPer10Minutes;
        frame += fr.dropFrames * 9 * d;
        if (m > fr.dropFrames)
            frame += fr.dropFrames * ((m - fr.dropFrames) / framesPerMinute);
    }

    const qint64 ff = frame % fr.nominal;
    const qint64 totalSeconds = frame / fr.nominal;

    return pad(totalSeconds / 3600, 2) + QLatin1Char(':')
         + pad(totalSeconds / 60 % 60, 2) + QLatin1Char(':')
         + pad(totalSeconds % 60, 2) + QLatin1Char(fr.dropFrame ? ';' : ':')
         + pad(ff, fr.nominal > 100 ? 3 : 2);
}

struct ParseResult
{
    bool ok = false;
    double seconds = 0.0;  // start time of the frame / entered time
    bool isFrameAccurate = false; // "HH:MM:SS:FF" form - "seconds" is the exact frame start
};

// Parses user input. Accepted forms (full-width characters are accepted too):
// - "HH:MM:SS:FF", "HH:MM:SS;FF" (SMPTE timecode, requires a valid frame rate),
// - "HH:MM:SS[.fff]", "MM:SS[.fff]", "SS[.fff]".
inline ParseResult toSeconds(const QString &input, double fps)
{
    ParseResult result;

    QString text = input.normalized(QString::NormalizationForm_KC).trimmed();
    text.remove(QLatin1Char(' '));
    if (text.isEmpty())
        return result;

    static const QRegularExpression timecodeRx(QStringLiteral(R"(^(\d+)[:;.](\d{1,2})[:;.](\d{1,2})[:;.,](\d{1,3})$)"));
    static const QRegularExpression timeRx(QStringLiteral(R"(^(?:(?:(\d+):)?(\d+):)?(\d+(?:[.,]\d+)?)$)"));

    if (const auto m = timecodeRx.match(text); m.hasMatch() && text.count(QLatin1Char(':')) + text.count(QLatin1Char(';')) >= 3)
    {
        if (!isValidFps(fps))
            return result;

        const FrameRate fr = frameRate(fps);
        const qint64 hh = m.captured(1).toLongLong();
        const qint64 mm = m.captured(2).toLongLong();
        const qint64 ss = m.captured(3).toLongLong();
        qint64 ff = m.captured(4).toLongLong();
        if (mm >= 60 || ss >= 60 || ff >= fr.nominal)
            return result;

        const qint64 totalMinutes = hh * 60 + mm;
        if (fr.dropFrame && ss == 0 && totalMinutes % 10 != 0 && ff < fr.dropFrames)
            ff = fr.dropFrames; // Non-existent drop-frame label, use the next valid frame

        qint64 frame = ((hh * 3600 + mm * 60 + ss) * fr.nominal) + ff;
        if (fr.dropFrame)
            frame -= fr.dropFrames * (totalMinutes - totalMinutes / 10);

        result.ok = true;
        result.seconds = frame / fps;
        result.isFrameAccurate = true;
        return result;
    }

    if (const auto m = timeRx.match(text); m.hasMatch())
    {
        const double hh = m.captured(1).isEmpty() ? 0.0 : m.captured(1).toDouble();
        const double mm = m.captured(2).isEmpty() ? 0.0 : m.captured(2).toDouble();
        const double ss = QString(m.captured(3)).replace(QLatin1Char(','), QLatin1Char('.')).toDouble();
        const bool hasHigherUnit = !m.captured(2).isEmpty();
        if (hasHigherUnit && ss >= 60.0)
            return result;
        if (!m.captured(1).isEmpty() && mm >= 60.0)
            return result;

        result.ok = true;
        result.seconds = hh * 3600.0 + mm * 60.0 + ss;
        return result;
    }

    return result;
}

}
