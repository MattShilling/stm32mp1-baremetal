#pragma once

#include <array>
#include <cmath>
#include <cstddef>
#include <functional>

#include "audio_stream_conf.hh"
#include "daisysp.h"
#include "lib/CoreModules/djembeCore.h"
#include "util/countzip.hh"
#include "util/math.hh"
#include "util/math_tables.hh"
#include "util/oscs.hh"
#include "util/zip.hh"

using AudioInBuffer = AudioStreamConf::AudioInBuffer;
using AudioOutBuffer = AudioStreamConf::AudioOutBuffer;
using AudioProcessFunction = std::function<void(AudioInBuffer &, AudioOutBuffer &)>;

namespace AudioDisplay
{

static inline float clampf(float v, float lo, float hi)
{
	return v < lo ? lo : (v > hi ? hi : v);
}

class ParamDualFMOsc {
	RampOscillator<AudioStreamConf::SampleRate> ramp{1};
	TriangleOscillator<AudioStreamConf::SampleRate> modulator{40};
	SineOscillator<AudioStreamConf::SampleRate> carrier{250};

public:
	float ramp_freq = 1.0f;
	float mod_base_freq = 40.0f;
	float carrier_base_freq = 20.0f;

	void process(AudioInBuffer & /*in_buffer*/, AudioOutBuffer &out_buffer)
	{
		ramp.set_frequency(ramp_freq);
		const float mod_base = mod_base_freq;
		const float car_base = carrier_base_freq;

		for (auto &out : out_buffer) {
			float freq_mult_1 = exp5Table.interp(ramp.process_float());
			modulator.set_frequency(mod_base * freq_mult_1);

			float freq_mult_2 = exp5Table.interp(modulator.process_float());
			carrier.set_frequency(car_base * freq_mult_2);
			carrier.process();

			out.chan[0] = modulator.val() >> 8;
			out.chan[1] = carrier.val() >> 8;
		}
	}
};

class ParamSineTriOsc {
	TriangleOscillator<AudioStreamConf::SampleRate> tri_osc{400};
	SineOscillator<AudioStreamConf::SampleRate> sine_osc{600};

public:
	float tri_freq = 400.0f;
	float sine_freq = 600.0f;

	void process(AudioInBuffer & /*in_buffer*/, AudioOutBuffer &out_buffer)
	{
		tri_osc.set_frequency(tri_freq);
		sine_osc.set_frequency(sine_freq);

		for (auto &out : out_buffer) {
			out.chan[0] = tri_osc.process() >> 8;
			out.chan[1] = sine_osc.process() >> 8;
		}
	}
};

class ParamHarmonicOsc {
	static constexpr int NumOscs = 16;

	daisysp::HarmonicOscillator<NumOscs> harm;
	daisysp::AdEnv env;

	const float scale[6] = {55.f, 65.41f, 73.42f, 82.41f, 98.f, 110.f};
	int note = 0;

public:
	float attack_s = 0.05f;
	float decay_s = 0.35f;
	float spread = 15.0f;

	ParamHarmonicOsc()
	{
		harm.Init(AudioStreamConf::SampleRate);
		harm.SetFirstHarmIdx(1);

		env.Init(AudioStreamConf::SampleRate);
		env.SetTime(daisysp::ADENV_SEG_ATTACK, attack_s);
		env.SetTime(daisysp::ADENV_SEG_DECAY, decay_s);
		env.SetMin(0.0f);
		env.SetMax(spread);
		env.SetCurve(0);
	}

	void process(AudioInBuffer & /*in_buffer*/, AudioOutBuffer &out_buffer)
	{
		env.SetTime(daisysp::ADENV_SEG_ATTACK, attack_s);
		env.SetTime(daisysp::ADENV_SEG_DECAY, decay_s);
		env.SetMax(spread);

		for (auto &out : out_buffer) {
			if (!env.GetCurrentSegment()) {
				env.Trigger();
				harm.SetFreq(scale[note]);
				note = (note + 1) % 6;
			}

			float center = env.Process();
			for (int i = 0; i < NumOscs; i++) {
				float dist = fabsf(center - (float)i) + 1.f;
				harm.SetSingleAmp(1.f / (dist * 10.f), i);
			}

			out.chan[0] = AudioStreamConf::AudioOutFrame::scaleOutput(harm.Process());
			out.chan[1] = out.chan[0];
		}
	}
};

class ParamReverbOsc {
	daisysp::ReverbSc verb;
	daisysp::Oscillator osc;
	daisysp::AdEnv env;
	daisysp::Metro tick;

	const float scale[6] = {110.f, 130.82f, 146.84f, 329.64f, 392.f, 440.f};
	int note = 0;

public:
	float feedback = 0.90f;
	float lp_freq = 18000.0f;
	float rate_hz = 1.0f;
	float decay_s = 0.10f;
	bool dry_right = false;

	ParamReverbOsc()
	{
		verb.Init(AudioStreamConf::SampleRate);
		verb.SetFeedback(feedback);
		verb.SetLpFreq(lp_freq);

		tick.Init(rate_hz, AudioStreamConf::SampleRate);

		env.Init(AudioStreamConf::SampleRate);
		env.SetTime(daisysp::ADENV_SEG_ATTACK, 0.01f);
		env.SetTime(daisysp::ADENV_SEG_DECAY, decay_s);
		env.SetMax(1.f);
		env.SetMin(0.f);
		env.SetCurve(0.f);

		osc.Init(AudioStreamConf::SampleRate);
		osc.SetFreq(440.f);
		osc.SetWaveform(daisysp::Oscillator::WAVE_TRI);
	}

	void process(AudioInBuffer & /*in_buffer*/, AudioOutBuffer &out_buffer)
	{
		verb.SetFeedback(feedback);
		verb.SetLpFreq(lp_freq);
		tick.SetFreq(rate_hz);
		env.SetTime(daisysp::ADENV_SEG_DECAY, decay_s);
		const bool use_dry_r = dry_right;

		for (auto &out : out_buffer) {
			if (tick.Process()) {
				env.Trigger();
				osc.SetFreq(scale[note]);
				note = (note + 1) % 6;
			}

			float sig = env.Process() * osc.Process();
			float out_left = 0.f;
			float out_right = 0.f;
			verb.Process(sig, sig, &out_left, &out_right);

			out.chan[0] = AudioStreamConf::AudioOutFrame::scaleOutput(out_left);
			out.chan[1] = AudioStreamConf::AudioOutFrame::scaleOutput(use_dry_r ? sig : out_right);
		}
	}
};

template<size_t NumDjembes = 8>
class ParamDjembeEnsemble {
	using Djembe = DjembeCore<AudioStreamConf::SampleRate>;

	std::array<Djembe, NumDjembes> djembes;
	float base_period_samples[NumDjembes];
	uint32_t trigger_counter[NumDjembes];
	static constexpr uint32_t trigger_pulse_width = 1000;

	float last_sharpness = -1.f;
	float last_gain_scale = -1.f;
	float last_strike_scale = -1.f;

public:
	float sharpness = 0.90f;
	float gain_scale = 1.00f;
	float strike_scale = 1.00f;
	float tempo_scale = 1.00f;

	ParamDjembeEnsemble()
	{
		for (auto [i, djembe] : countzip(djembes)) {
			float f = static_cast<float>(i);
			base_period_samples[i] = ((f + 3.f) / 6.f) * AudioStreamConf::SampleRate;
			trigger_counter[i] = 0;

			djembe.set_param(Djembe::Freq, 1.f / (f + 1.3f));
			djembe.set_param(Djembe::Gain, 0.5f + (f / 16.f));
			djembe.set_param(Djembe::Sharpness, sharpness);
			djembe.set_param(Djembe::Strike, 0.6f + (f / 12.f));
			djembe.update();
		}
		last_sharpness = sharpness;
		last_gain_scale = gain_scale;
		last_strike_scale = strike_scale;
	}

	void process(AudioInBuffer & /*in_buffer*/, AudioOutBuffer &out_buffer)
	{
		const float sh = sharpness;
		const float gs = gain_scale;
		const float ss = strike_scale;
		const float ts = tempo_scale > 0.01f ? tempo_scale : 0.01f;

		if (sh != last_sharpness || gs != last_gain_scale || ss != last_strike_scale) {
			for (auto [i, djembe] : countzip(djembes)) {
				float f = static_cast<float>(i);
				djembe.set_param(Djembe::Sharpness, clampf(sh, 0.1f, 1.0f));
				djembe.set_param(Djembe::Gain, clampf((0.5f + (f / 16.f)) * gs, 0.05f, 1.5f));
				djembe.set_param(Djembe::Strike, clampf((0.6f + (f / 12.f)) * ss, 0.05f, 1.2f));
			}
			last_sharpness = sh;
			last_gain_scale = gs;
			last_strike_scale = ss;
		}

		for (auto &out : out_buffer) {
			float left_mix = 0.f;
			float right_mix = 0.f;

			for (auto [i, djembe] : countzip(djembes)) {
				if (trigger_counter[i] >= trigger_pulse_width) {
					djembe.set_input(Djembe::Trigger, 1.f);
				} else if (trigger_counter[i] == 0) {
					djembe.set_input(Djembe::Trigger, 0.f);
					uint32_t period = static_cast<uint32_t>(base_period_samples[i] / ts);
					trigger_counter[i] = period > trigger_pulse_width + 1 ? period : trigger_pulse_width + 1;
				}
				trigger_counter[i]--;

				djembe.update();

				float o = djembe.get_output(0);
				float pan = static_cast<float>(i) / static_cast<float>(NumDjembes - 1);
				left_mix += o * pan;
				right_mix += o * (1.f - pan);
			}

			out.chan[0] = AudioStreamConf::AudioOutFrame::scaleOutput(left_mix * 2.f);
			out.chan[1] = AudioStreamConf::AudioOutFrame::scaleOutput(right_mix * 2.f);
		}
	}
};

class SynthController {
public:
	enum Synths : size_t {
		Passthrough,
		DualFMOscillators,
		MonoTriOsc,
		HarmonicOsc,
		ReverbOsc,
		DualDjembe,

		NumSynths,
	};

	static constexpr std::array<const char *, NumSynths> names{
		"Passthrough",
		"Dual FM Osc",
		"Sine & Tri Osc",
		"Harmonic Osc",
		"Reverb Osc",
		"Eight Djembes",
	};

	static constexpr std::array<const char *, NumSynths> short_names{
		"Passthru",
		"Dual FM",
		"Sin/Tri",
		"Harmonic",
		"Reverb",
		"Djembes",
	};

	explicit SynthController(Synths init_synth = HarmonicOsc)
		: current_(init_synth)
	{
		process_func_[Passthrough] = [](AudioInBuffer &in_buffer, AudioOutBuffer &out_buffer) {
			for (auto [in, out] : zip(in_buffer, out_buffer)) {
				out.chan[0] = in.chan[0];
				out.chan[1] = in.chan[1];
			}
		};

		process_func_[DualFMOscillators] = [this](AudioInBuffer &in_buffer, AudioOutBuffer &out_buffer) {
			dual_fm_.process(in_buffer, out_buffer);
		};

		process_func_[MonoTriOsc] = [this](AudioInBuffer &in_buffer, AudioOutBuffer &out_buffer) {
			sine_tri_.process(in_buffer, out_buffer);
		};

		process_func_[HarmonicOsc] = [this](AudioInBuffer &in_buffer, AudioOutBuffer &out_buffer) {
			harmonic_.process(in_buffer, out_buffer);
		};

		// Allocate reverb on heap (~385 KB), matching audio_processor
		reverb_ = new ParamReverbOsc();
		process_func_[ReverbOsc] = [this](AudioInBuffer &in_buffer, AudioOutBuffer &out_buffer) {
			reverb_->process(in_buffer, out_buffer);
		};

		process_func_[DualDjembe] = [this](AudioInBuffer &in_buffer, AudioOutBuffer &out_buffer) {
			djembes_.process(in_buffer, out_buffer);
		};
	}

	void select_synth(Synths s) { current_ = s; }

	void next_synth()
	{
		current_ = static_cast<Synths>((static_cast<size_t>(current_) + 1) % NumSynths);
	}

	Synths current_synth() const { return current_; }

	const char *current_synth_name() const { return names[current_]; }

	AudioProcessFunction &get_current_process() { return process_func_[current_]; }

	ParamDualFMOsc &dual_fm() { return dual_fm_; }
	ParamSineTriOsc &sine_tri() { return sine_tri_; }
	ParamHarmonicOsc &harmonic() { return harmonic_; }
	ParamReverbOsc &reverb() { return *reverb_; }
	ParamDjembeEnsemble<8> &djembes() { return djembes_; }

private:
	Synths current_;
	ParamDualFMOsc dual_fm_;
	ParamSineTriOsc sine_tri_;
	ParamHarmonicOsc harmonic_;
	ParamReverbOsc *reverb_;
	ParamDjembeEnsemble<8> djembes_;
	std::array<AudioProcessFunction, NumSynths> process_func_;
};

} // namespace AudioDisplay
