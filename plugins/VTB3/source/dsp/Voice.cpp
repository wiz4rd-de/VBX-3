#include "Voice.h"

namespace vtb3
{

void Voice::prepare(double hostSampleRate, const VoiceParameters& current)
{
    sampleRate = hostSampleRate;
    parameters = current;
}

void Voice::setParameters(const VoiceParameters& target) noexcept { parameters = target; }

VoiceOutput Voice::process(const ControlFrame& control, const VoiceHooks* hooks, VoiceProbes* probes) noexcept
{
    (void) hooks;
    constexpr float v12 = 11.85f;

    VoiceOutput out;
    out.main = 0.0f;
    out.cvVolts = static_cast<float>(dacVolts(control.dacCode));
    out.gateVolts = control.cpuGate ? v12 : 0.0f;

    if (probes != nullptr)
    {
        *probes = VoiceProbes {};
        probes->cv = out.cvVolts;
        probes->gate = out.gateVolts;
        probes->mixout = 5.4f;
        probes->smoothed = { parameters.tuning, parameters.cutoff, parameters.resonance, parameters.envmod,
                             parameters.decay,  parameters.accent, parameters.volume };
        probes->waveformMix = parameters.waveform == Waveform::square ? 1.0f : 0.0f;
    }
    return out;
}

} // namespace vtb3
