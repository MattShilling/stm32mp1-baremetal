#pragma once

#include "synths.hh"
#include <cstdint>
#include <functional>

void audio_ui_init(AudioDisplay::SynthController &synths, std::function<void()> on_synth_changed);
void audio_ui_sync_synth();
void audio_ui_set_cpu_load(uint32_t load_pct);
