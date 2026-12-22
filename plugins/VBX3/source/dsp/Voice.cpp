#include "Voice.h"

#include "Circuit.h"

#include <algorithm>
#include <cmath>

namespace vbx3
{

namespace
{
using namespace dsp;

constexpr double smoothingTime = 0.005; // R-PAR-1
constexpr double crossfadeTime = 0.005;
constexpr double slideTimeConstant = 100.3e3 * 0.22e-6; // A.3: 22.07 ms
constexpr double inputDivider = 2.2e3 / (220e3 + 2.2e3); // R62 / R70: 0.0099 (A.6)
constexpr double vcaWeightFilter = 2.2 / 222.2;           // A.10
constexpr double vcaWeightResonance = 2.2 / 102.2;
constexpr double vcaTransresistance = 52.5e3;
constexpr double vcaMin = -4.5, vcaMax = 5.7;
constexpr double mixerBias = 5.4, mixerMin = 0.2, mixerMax = 11.6; // A.11
constexpr double jackScale = 1.0 / 6.5;                            // R-OUT-1
constexpr double gateLeakageVolts = 1e-6;                          // below: leakage, bus reads 0 V
constexpr double decayPot = 1e6;
constexpr double minIf = 1e-15; // floor for the log-domain interpolation of I_f

inline double pitchHz(double cv, double tuning) noexcept
{
    return 110.0 * std::exp2(cv - 2.75 + 700.0 * tuning / 1200.0); // R-V-1, A.4
}

inline double resonanceWiper(double rotation) noexcept
{
    const double w = taperB(rotation);
    return w / (1.0 + 50e3 * w * (1.0 - w) / 50.5e3); // rho' (A.6)
}

inline double volumeGain(double rotation) noexcept
{
    const double a = taperA(rotation);
    return 100e3 * a / (47e3 + 50e3 * a * (1.0 - a)); // A.11
}

std::array<double, 7> rotations(const VoiceParameters& p) noexcept
{
    return { p.tuning, p.cutoff, p.resonance, p.envmod, p.decay, p.accent, p.volume };
}
} // namespace

void Voice::prepare(double hostSampleRate, const VoiceParameters& current)
{
    const int factor = std::max(1, static_cast<int>(std::lround(192000.0 / hostSampleRate)));
    prepareInternal(hostSampleRate, current, trimmersFor(hostSampleRate * factor));
}

void Voice::prepareWithTrimmers(double hostSampleRate, const VoiceParameters& current, double tm3, double gRes)
{
    const int factor = std::max(1, static_cast<int>(std::lround(192000.0 / hostSampleRate)));
    prepareInternal(hostSampleRate, current, TrimmerSet { hostSampleRate * factor, tm3, gRes });
}

void Voice::prepareInternal(double hostSampleRate, const VoiceParameters& current, const TrimmerSet& t)
{
    hostRate = hostSampleRate;
    oversampling = std::max(1, static_cast<int>(std::lround(192000.0 / hostSampleRate)));
    trim = t;
    const double fsInternal = hostRate * oversampling;

    // R-PAR-1: smoothers at the current values without a ramp.
    const auto r = rotations(current);
    for (std::size_t i = 0; i < smoothers.size(); ++i)
    {
        smoothers[i].setup(smoothingTime, hostRate);
        smoothers[i].snap(r[i]);
    }
    waveformTarget = current.waveform;
    mixTarget = current.waveform == Waveform::square ? 1.0 : 0.0;
    mix = mixTarget;
    mixStep = 1.0 / (crossfadeTime * hostRate);

    // A.3: CV 2.000 V (DAC code 23), Slide Line off.
    cv = dacVolts(initialDacCode);
    slideCoefficient = 1.0 - std::exp(-1.0 / (slideTimeConstant * hostRate));

    // A.13: shaper states after 100 ms of saw at CV 2.000 V (silent pre-roll).
    oscillator.prepare(fsInternal);
    oscillator.preRoll(pitchHz(cv, current.tuning), 0.100);

    filter.prepare(fsInternal);
    envelope.prepare(hostRate);

    CutoffControl::Knobs knobs { current.cutoff, current.envmod, current.resonance, current.accent };
    control.prepare(hostRate, trim.tm3);
    control.reset(knobs);

    hpInput.setup(0.72, fsInternal);
    hpVca1.setup(71.6, fsInternal);
    hpVca2.setup(156.0, fsInternal);
    hpMix1.setup(3.2, fsInternal);
    hpMix2.setup(3.4, fsInternal);
    hpOut.setup(1.6, hostRate);
    const double vcfin0 = (1.0 - mix) * oscillator.saw() + mix * oscillator.sqr();
    hpInput.restAt(vcfin0);
    hpVca1.restAt(0.0);
    hpVca2.restAt(0.0);
    hpMix1.restAt(0.0);
    hpMix2.restAt(0.0);
    hpOut.restAt(0.0);

    decimator.prepare(oversampling, hostRate);

    // Interpolation start values: the rest values of I_f and I_ctl (0).
    const auto rest = control.process(0.0, false, knobs);
    control.reset(knobs);
    logIfPrevious = std::log(std::max(rest.iF, minIf));
    iCtlPrevious = 0.0;
}

void Voice::recoverFromNonFinite() noexcept
{
    VoiceParameters current;
    current.tuning = static_cast<float>(smoothers[0].target);
    current.cutoff = static_cast<float>(smoothers[1].target);
    current.resonance = static_cast<float>(smoothers[2].target);
    current.envmod = static_cast<float>(smoothers[3].target);
    current.decay = static_cast<float>(smoothers[4].target);
    current.accent = static_cast<float>(smoothers[5].target);
    current.volume = static_cast<float>(smoothers[6].target);
    current.waveform = waveformTarget;

    const auto r = rotations(current);
    const auto defaults = rotations(VoiceParameters {});
    for (std::size_t i = 0; i < smoothers.size(); ++i)
        smoothers[i].snap(std::isfinite(r[i]) ? r[i] : defaults[i]);
    mix = mixTarget;

    cv = dacVolts(initialDacCode);
    const double fsInternal = hostRate * oversampling;
    oscillator.prepare(fsInternal);
    oscillator.preRoll(pitchHz(cv, smoothers[0].value), 0.100);
    filter.reset();
    envelope.reset();
    const CutoffControl::Knobs knobs { smoothers[1].value, smoothers[3].value, smoothers[2].value, smoothers[5].value };
    control.reset(knobs);

    const double vcfin0 = (1.0 - mix) * oscillator.saw() + mix * oscillator.sqr();
    hpInput.restAt(vcfin0);
    hpVca1.restAt(0.0);
    hpVca2.restAt(0.0);
    hpMix1.restAt(0.0);
    hpMix2.restAt(0.0);
    hpOut.restAt(0.0);
    decimator.reset();

    const auto rest = control.process(0.0, false, knobs);
    control.reset(knobs);
    logIfPrevious = std::log(std::max(rest.iF, minIf));
    iCtlPrevious = 0.0;
}

void Voice::setParameters(const VoiceParameters& target) noexcept
{
    const auto r = rotations(target);
    for (std::size_t i = 0; i < smoothers.size(); ++i)
        smoothers[i].target = r[i];
    if (target.waveform != waveformTarget)
    {
        waveformTarget = target.waveform;
        mixTarget = target.waveform == Waveform::square ? 1.0 : 0.0;
    }
}

VoiceOutput Voice::process(const ControlFrame& frame, const VoiceHooks* hooks, VoiceProbes* probes) noexcept
{
    // ---- R-PAR-1 smoothing (values at this sample) -------------------------------------------------
    double p[7];
    for (std::size_t i = 0; i < smoothers.size(); ++i)
        p[i] = smoothers[i].next();
    const double tuning = p[0], cutoff = p[1], resonance = p[2], envmod = p[3], decay = p[4], accent = p[5],
                 volume = p[6];

    const double mixNow = mix;
    if (mix < mixTarget)
        mix = std::min(mixTarget, mix + mixStep);
    else if (mix > mixTarget)
        mix = std::max(mixTarget, mix - mixStep);
    const double mixNext = mix;

    // ---- A.3 DAC, slide, CV ------------------------------------------------------------------------
    const double target = dacVolts(frame.dacCode);
    double cvNow;
    if (frame.slideLine)
    {
        cvNow = cv;
        const double d = target - cv;
        cv = std::abs(d) < 1e-12 ? target : cv + d * slideCoefficient;
    }
    else
    {
        cv = target;
        cvNow = target;
    }
    cvNow = std::clamp(cvNow, 0.0, VREF);

    // ---- A.9 gate, trigger, envelopes (host rate) --------------------------------------------------
    const bool freeze = hooks != nullptr && hooks->freezeEnvelopes;
    const double decayResistance = frame.accent ? R_SWITCH : decayPot * taperA(decay);
    const auto env = envelope.process(frame.cpuGate, decayResistance, freeze);

    // ---- A.7, A.8 cutoff and accent (host rate) ----------------------------------------------------
    const CutoffControl::Knobs knobs { cutoff, envmod, resonance, accent };
    const auto ctl = control.process(env.env, frame.accent, knobs);
    const double iCtl = env.iVeg + ctl.iAcc;
    const double logIf = std::log(std::max(ctl.iF, minIf));

    // ---- Internal rate: VCO, shaper, filter, VCA, mixer --------------------------------------------
    const double frequency = pitchHz(cvNow, tuning);
    const double rho = resonanceWiper(resonance);
    const double gVolume = volumeGain(volume);
    const int m = oversampling;
    const double invM = 1.0 / m;

    const bool holdVcfin = hooks != nullptr && hooks->holdVcfin;
    const bool replaceVin = hooks != nullptr && hooks->replaceVin;
    const bool replaceVcfout = hooks != nullptr && hooks->replaceVcfout;

    VoiceProbes sampleProbes;
    double filterStates = 0.0; // N-10 guard: sum of the filter nodes of the last internal sample
    for (int k = 0; k < m; ++k)
    {
        oscillator.process(frequency);
        const double saw = oscillator.saw();
        const double sqr = oscillator.sqr();
        const double g = mixNow + (mixNext - mixNow) * (k * invM);
        double vcfin = (1.0 - g) * saw + g * sqr;
        if (holdVcfin)
            vcfin = hooks->vcfin;

        double vin = 0.0, inputPairCorrection = 0.0;
        if (!holdVcfin && !replaceVin && oscillator.needsBandLimit(g > 0.0))
        {
            // Band-limiting behind the input pair's tanh (D-ALIAS-2, Oscillator.h). Around a saw
            // reset and on the shaper's turn-on edge the pair gets the VCFIN without the polyBLEP,
            // and the difference between the triangle-kernel average of its tanh and the tanh of
            // that value is added to the pair's output. C17's state and the feedback voltage are
            // taken as constant over the kernel (0.72 Hz, and one sample of the loop).
            const double scale = inputDivider * hpInput.inv / (2.0 * VT);
            const double c0 = -scale * hpInput.s - filter.feedbackVolts() / (2.0 * VT);
            const double naive = (1.0 - g) * oscillator.naiveSaw() + g * oscillator.naiveSqr();
            inputPairCorrection = oscillator.bandLimitedTanh(scale * (1.0 - g), scale * g, c0)
                                  - fastTanh(scale * naive + c0);
            vin = inputDivider * hpInput.peek(naive);
            hpInput.commit(vcfin);
        }
        else
        {
            vin = inputDivider * hpInput.process(vcfin);
            if (replaceVin)
                vin = hooks->vin;
        }

        const double frac = (k + 1) * invM;
        const double iF = std::exp(logIfPrevious + (logIf - logIfPrevious) * frac);
        const double iCtlK = iCtlPrevious + (iCtl - iCtlPrevious) * frac;

        const auto f = filter.process(vin, iF, rho, trim.gRes, replaceVcfout, replaceVcfout ? hooks->vcfout : 0.0,
                                      inputPairCorrection);
        filterStates = f.ladder + f.vcfout + f.resw;

        const double v3 = vcaWeightFilter * hpVca1.process(f.vcfout) + vcaWeightResonance * hpVca2.process(f.resw);
        const double vO = std::clamp(vcaTransresistance * iCtlK * fastTanh(v3 / (2.0 * VT)), vcaMin, vcaMax);
        const double mixout = std::clamp(mixerBias - gVolume * hpMix2.process(hpMix1.process(vO)), mixerMin, mixerMax);
        decimator.push(mixout - mixerBias);

        if (k == 0 && probes != nullptr)
        {
            sampleProbes.saw = static_cast<float>(saw);
            sampleProbes.sqr = static_cast<float>(sqr);
            sampleProbes.vcfin = static_cast<float>(vcfin);
            sampleProbes.ladder = static_cast<float>(f.ladder);
            sampleProbes.vcfout = static_cast<float>(f.vcfout);
            sampleProbes.resw = static_cast<float>(f.resw);
            sampleProbes.v3 = static_cast<float>(v3);
            sampleProbes.mixout = static_cast<float>(mixout);
            sampleProbes.waveformMix = static_cast<float>(g);
        }
    }
    logIfPrevious = logIf;
    iCtlPrevious = iCtl;

    const double jack = hpOut.process(decimator.output());

    // N-10: one finiteness test per host sample over the output and the filter, envelope and cutoff
    // states (a NaN or infinity anywhere makes the sum non-finite). Normal output is untouched; a
    // non-finite state restarts the Voice from the DC operating point and this sample outputs 0.
    if (!std::isfinite(jack + filterStates + env.env + env.gate + env.ce + env.iVeg + ctl.iF + ctl.vC13 + ctl.iAcc
                       + cv + logIfPrevious))
    {
        recoverFromNonFinite();
        VoiceOutput silent;
        silent.cvVolts = static_cast<float>(cv);
        if (probes != nullptr)
            *probes = VoiceProbes {};
        return silent;
    }

    VoiceOutput out;
    out.main = static_cast<float>(jack * jackScale);
    out.cvVolts = static_cast<float>(cvNow);
    // GATE OUT (Appendix C: GATE through 1 k and a diode, 0 V / +12 V): the transistor leakage of the
    // Ebers-Moll model (I_S scale, about 0.4 nV across R145 at rest) is not passed to the bus, so
    // the CV/Gate bus reads exactly 0 V without a Note (D-V-3).
    out.gateVolts = env.gate > gateLeakageVolts ? static_cast<float>(env.gate) : 0.0f;

    if (probes != nullptr)
    {
        *probes = sampleProbes;
        probes->cv = out.cvVolts;
        probes->gate = static_cast<float>(env.gate);
        probes->env = static_cast<float>(env.env);
        probes->ce = static_cast<float>(env.ce);
        probes->iF = static_cast<float>(ctl.iF);
        probes->vC13 = static_cast<float>(ctl.vC13);
        probes->iVeg = static_cast<float>(env.iVeg);
        probes->iAcc = static_cast<float>(ctl.iAcc);
        probes->iCtl = static_cast<float>(iCtl);
        for (std::size_t i = 0; i < 7; ++i)
            probes->smoothed[i] = static_cast<float>(p[i]);
    }
    return out;
}

} // namespace vbx3
