// SPDX-FileCopyrightText: 2026 CreateArk
// SPDX-License-Identifier: LGPL-3.0-or-later

// Unit test for Timecode::fromSeconds()
// Build: g++ -std=c++17 tests/TimecodeTest.cpp -Isrc/gui <QtCore flags> -o timecode_test

#include <Timecode.hpp>

#include <cstdio>

static int g_failures = 0;

static void check(double seconds, double fps, const char *expected)
{
    const QString actual = Timecode::fromSeconds(seconds, fps);
    const bool ok = (actual == QLatin1String(expected));
    std::printf("%s  t=%.6f fps=%.5f -> %s (expected %s)\n", ok ? "OK  " : "FAIL", seconds, fps, qPrintable(actual), expected);
    if (!ok)
        ++g_failures;
}

int main()
{
    // Integer frame rates
    check(0.0, 25.0, "00:00:00:00");
    check(0.04, 25.0, "00:00:00:01");
    check(1.0, 25.0, "00:00:01:00");
    check(1.96, 25.0, "00:00:01:24");
    check(3661.52, 25.0, "01:01:01:13");
    check(59.0 + 29.0 / 30.0, 30.0, "00:00:59:29");
    check(10.0 / 60.0, 60.0, "00:00:00:10");

    // 23.976 -> non-drop-frame with nominal 24 fps (frame counting)
    const double fps23976 = 24000.0 / 1001.0;
    check(24.0 / fps23976, fps23976, "00:00:01:00");
    check(23.0 / fps23976, fps23976, "00:00:00:23");

    // 29.97 -> drop-frame
    const double fps2997 = 30000.0 / 1001.0;
    check(0.0, fps2997, "00:00:00;00");
    check(1799.0 / fps2997, fps2997, "00:00:59;29");
    check(1800.0 / fps2997, fps2997, "00:01:00;02"); // frames 00 and 01 are dropped
    check(17982.0 / fps2997, fps2997, "00:10:00;00"); // no drop at 10 minute boundaries
    check(107892.0 / fps2997, fps2997, "01:00:00;00");

    // 59.94 -> drop-frame (4 frames)
    const double fps5994 = 60000.0 / 1001.0;
    check(3599.0 / fps5994, fps5994, "00:00:59;59");
    check(3600.0 / fps5994, fps5994, "00:01:00;04"); // frames 00-03 are dropped

    // Unknown frame rate -> milliseconds
    check(83.25, 0.0, "00:01:23.250");
    check(83.25, qQNaN(), "00:01:23.250");

    // Invalid timestamps
    check(-1.0, 25.0, "00:00:00:00");
    check(qQNaN(), 25.0, "00:00:00:00");

    if (g_failures)
    {
        std::printf("\n%d test(s) failed\n", g_failures);
        return 1;
    }
    std::printf("\nAll tests passed\n");
    return 0;
}
