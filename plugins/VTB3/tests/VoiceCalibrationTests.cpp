// Voice: Appendix B.1 virtual trimmers TM3 and G_RES.
//
// The stored constants (source/dsp/Trimmers.h) are solved offline per internal rate by the hidden
// test below (run it with `VTB3Tests "[.calibrate]"`): TM3 by a secant solve of the B.2 ring
// frequency for 500 Hz, then G_RES by a secant solve of the B.2 ring decay rate for 2.45 dB/ms,
// alternated until both move by less than 0.01 %. Host rate 44.1 kHz gives internal 176.4 kHz,
// 48 kHz gives 192 kHz (96 kHz also runs at 192 kHz internally).

#include "VoiceChecks.h"

#include "../source/dsp/Trimmers.h"

#include <catch2/catch_test_macros.hpp>

#include <cstdio>

using namespace vtb3;
using namespace vtb3::test;
using namespace vtb3::test::voice;

TEST_CASE("VTB3 Voice: the stored B.1 trimmers are in their expected ranges", "[voice]")
{
    for (const auto& t : dsp::storedTrimmers)
    {
        CHECK(t.tm3 >= 95e3);
        CHECK(t.tm3 <= 120e3);
        CHECK(t.gRes >= 0.74);
        CHECK(t.gRes <= 0.80);
    }
    CHECK(dsp::trimmersFor(44100.0 * 4).internalRate == 176400.0);
    CHECK(dsp::trimmersFor(96000.0 * 2).internalRate == 192000.0);
    CHECK(dsp::trimmersFor(22050.0 * 8).internalRate == 176400.0);
}

TEST_CASE("VTB3 Voice: solve the B.1 trimmers TM3 and G_RES", "[.calibrate]")
{
    const auto p = calibrationSettings();
    for (double fs : { 44100.0, 48000.0 })
    {
        const auto stored = dsp::trimmersFor(fs * std::round(192000.0 / fs));
        double tm3 = stored.tm3, g = stored.gRes;
        const auto ring = [&](double t, double gr) {
            const std::pair<double, double> trimmers { t, gr };
            return ringMeasurement(fs, p, 500.0, false, &trimmers);
        };
        const auto secant = [](double a, double b, auto error, double tolerance) {
            double fa = error(a), fb = error(b);
            for (int k = 0; k < 8 && std::abs(fb) > tolerance && fb != fa; ++k)
            {
                const double c = b - fb * (b - a) / (fb - fa);
                a = b;
                fa = fb;
                b = c;
                fb = error(b);
            }
            return b;
        };
        for (int round = 0; round < 8; ++round)
        {
            const double tm3New =
                secant(tm3, tm3 * 1.002, [&](double t) { return ring(t, g).frequency - 500.0; }, 1e-4);
            const double gNew =
                secant(g, g * 1.002, [&](double gr) { return ring(tm3New, gr).decayDbPerMs - 2.45; }, 1e-5);
            const bool done = std::abs(tm3New / tm3 - 1.0) < 1e-4 && std::abs(gNew / g - 1.0) < 1e-4;
            tm3 = tm3New;
            g = gNew;
            if (done)
                break;
        }
        const auto r = ring(tm3, g);
        std::printf("B.1 at %.1f kHz (internal %.1f kHz): TM3 %.1f ohm, G_RES %.5f; ring %.4f Hz, %.5f dB/ms\n",
                    fs / 1000.0, stored.internalRate / 1000.0, tm3, g, r.frequency, r.decayDbPerMs);
        CHECK(std::abs(tm3 / stored.tm3 - 1.0) < 1e-3);
        CHECK(std::abs(g / stored.gRes - 1.0) < 1e-3);
    }
}
