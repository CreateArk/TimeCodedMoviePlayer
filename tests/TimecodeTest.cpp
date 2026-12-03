// SPDX-FileCopyrightText: 2026 CreateArk
// SPDX-License-Identifier: LGPL-3.0-or-later

// Unit test for Timecode::fromSeconds()
// Build: g++ -std=c++17 tests/TimecodeTest.cpp -Isrc/gui <QtCore flags> -o timecode_test

#include <Timecode.hpp>

#include <cstdio>
#include <cmath>

static int g_failures = 0;

static void check(double seconds, double fps, const char *expected)
{
    const QString actual = Timecode::fromSeconds(seconds, fps);
    const bool ok = (actual == QLatin1String(expected));
    std::printf("%s  t=%.6f fps=%.5f -> %s (expected %s)\n", ok ? "OK  " : "FAIL", seconds, fps, qPrintable(actual), expected);
    if (!ok)
        ++g_failures;
}

static void checkParse(const char *text, double fps, bool ok, double expectedSeconds = 0.0, bool frameAccurate = false)
{
    const auto r = Timecode::toSeconds(QString::fromUtf8(text), fps);
    const bool pass = (r.ok == ok) && (!ok || (std::fabs(r.seconds - expectedSeconds) < 1e-6 && r.isFrameAccurate == frameAccurate));
    std::printf("%s  parse '%s' fps=%.5f -> ok=%d t=%.6f exact=%d (expected ok=%d t=%.6f exact=%d)\n",
        pass ? "OK  " : "FAIL", text, fps, r.ok, r.seconds, r.isFrameAccurate, ok, expectedSeconds, frameAccurate);
    if (!pass)
        ++g_failures;
}

static void checkRoundTrip(double fps, qint64 maxFrame, qint64 step)
{
    qint64 bad = 0;
    for (qint64 n = 0; n <= maxFrame; n += step)
    {
        const QString tc = Timecode::fromSeconds(n / fps, fps);
        const auto r = Timecode::toSeconds(tc, fps);
        if (!r.ok || std::llround(r.seconds * fps) != n)
        {
            if (bad++ < 5)
                std::printf("FAIL  round trip fps=%.5f frame=%lld tc=%s\n", fps, n, qPrintable(tc));
        }
    }
    std::printf("%s  round trip fps=%.5f frames 0..%lld\n", bad ? "FAIL" : "OK  ", fps, maxFrame);
    if (bad)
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

    // Parsing
    checkParse("00:00:10:05", 25.0, true, 10.2, true);
    checkParse("01:01:01:13", 25.0, true, 3661.52, true);
    checkParse("00:00:10:25", 25.0, false); // frame out of range
    checkParse("00:00:10:05", 0.0, false); // timecode needs frame rate
    checkParse("00:01:00;02", fps2997, true, 1800.0 / fps2997, true);
    checkParse("00:01:00;00", fps2997, true, 1800.0 / fps2997, true); // non-existent label -> next frame
    checkParse("00:10:00;00", fps2997, true, 17982.0 / fps2997, true);
    checkParse("00:01:00:04", fps5994, true, 3600.0 / fps5994, true);
    checkParse("00:00:01:00", fps23976, true, 24.0 / fps23976, true);
    checkParse("1:02:03", 25.0, true, 3723.0);
    checkParse("1:02:03.5", 25.0, true, 3723.5);
    checkParse("02:03", 25.0, true, 123.0);
    checkParse("90", 25.0, true, 90.0);
    checkParse("12.25", 0.0, true, 12.25);
    checkParse(" 00:00:12.250 ", 0.0, true, 12.25);
    checkParse("\xEF\xBC\x90\xEF\xBC\x91\xEF\xBC\x9A\xEF\xBC\x93\xEF\xBC\x90", 25.0, true, 90.0); // full-width "01:30"
    checkParse("00:61", 25.0, false);
    checkParse("abc", 25.0, false);
    checkParse("", 25.0, false);
    checkParse("1:2:3:4:5", 25.0, false);

    // Round trip: fromSeconds() -> toSeconds() must return the same frame
    checkRoundTrip(25.0, 25 * 3600 * 2, 7);
    checkRoundTrip(fps23976, 24 * 3600 * 2, 7);
    checkRoundTrip(fps2997, 30 * 3600 * 2, 1);
    checkRoundTrip(fps5994, 60 * 3600 * 2, 3);

    if (g_failures)
    {
        std::printf("\n%d test(s) failed\n", g_failures);
        return 1;
    }
    std::printf("\nAll tests passed\n");
    return 0;
}
