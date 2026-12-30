#include "audio_ui.hh"
#include "lvgl.h"
#include <array>

namespace
{

// Dark-mode palette
constexpr uint32_t kColorBg = 0x0F141C;
constexpr uint32_t kColorCard = 0x18202C;
constexpr uint32_t kColorBorder = 0x273244;
constexpr uint32_t kColorText = 0xE8EEF6;
constexpr uint32_t kColorMuted = 0x8A99B0;
constexpr uint32_t kColorFooter = 0x64748B;
constexpr uint32_t kColorAccent = 0x38BDF8;
constexpr uint32_t kColorAccentText = 0x0B111A;
constexpr uint32_t kColorTrack = 0x253042;
constexpr uint32_t kColorGreen = 0x22C55E;
constexpr uint32_t kColorAmber = 0xF59E0B;
constexpr uint32_t kColorRed = 0xEF4444;

enum class Fmt : uint8_t {
	IntHz,
	Dec1Hz,
	Dec2Hz,
	MsFromMillis,
	Dec1,
	Dec2,
	Dec2Mul,
};

struct SliderBinding {
	lv_obj_t *value_label = nullptr;
	float *target = nullptr;
	float scale = 1.0f;
	Fmt fmt = Fmt::Dec2;
};

struct UIState {
	AudioDisplay::SynthController *synths = nullptr;
	std::function<void()> on_synth_changed;

	lv_obj_t *cpu_pill_label = nullptr;
	lv_obj_t *load_pct_label = nullptr;
	lv_obj_t *load_bar = nullptr;
	lv_obj_t *synth_title = nullptr;
	lv_obj_t *params_container = nullptr;
	std::array<lv_obj_t *, AudioDisplay::SynthController::NumSynths> synth_btns{};

	std::array<SliderBinding, 6> bindings{};
	size_t binding_count = 0;
};

UIState g_ui;

static void format_scaled(char *buf, size_t len, int32_t v, Fmt fmt)
{
	switch (fmt) {
	case Fmt::IntHz:
		lv_snprintf(buf, len, "%ld Hz", (long)v);
		break;
	case Fmt::Dec1Hz:
		lv_snprintf(buf, len, "%ld.%ld Hz", (long)(v / 10), (long)(v % 10));
		break;
	case Fmt::Dec2Hz:
		lv_snprintf(buf, len, "%ld.%02ld Hz", (long)(v / 100), (long)(v % 100));
		break;
	case Fmt::MsFromMillis:
		lv_snprintf(buf, len, "%ld ms", (long)v);
		break;
	case Fmt::Dec1:
		lv_snprintf(buf, len, "%ld.%ld", (long)(v / 10), (long)(v % 10));
		break;
	case Fmt::Dec2:
		lv_snprintf(buf, len, "%ld.%02ld", (long)(v / 100), (long)(v % 100));
		break;
	case Fmt::Dec2Mul:
		lv_snprintf(buf, len, "%ld.%02ldx", (long)(v / 100), (long)(v % 100));
		break;
	}
}

static void style_card(lv_obj_t *obj, int32_t pad_v, int32_t pad_h)
{
	lv_obj_set_style_bg_color(obj, lv_color_hex(kColorCard), 0);
	lv_obj_set_style_bg_opa(obj, LV_OPA_COVER, 0);
	lv_obj_set_style_border_color(obj, lv_color_hex(kColorBorder), 0);
	lv_obj_set_style_border_width(obj, 1, 0);
	lv_obj_set_style_radius(obj, 12, 0);
	lv_obj_set_style_pad_ver(obj, pad_v, 0);
	lv_obj_set_style_pad_hor(obj, pad_h, 0);
	lv_obj_set_scrollable(obj, false);
}

static void slider_event_cb(lv_event_t *e)
{
	auto *binding = static_cast<SliderBinding *>(lv_event_get_user_data(e));
	if (!binding || !binding->target || !binding->value_label)
		return;

	lv_obj_t *slider = static_cast<lv_obj_t *>(lv_event_get_target(e));
	int32_t val = lv_slider_get_value(slider);
	*binding->target = static_cast<float>(val) / binding->scale;

	char buf[24];
	format_scaled(buf, sizeof(buf), val, binding->fmt);
	lv_label_set_text(binding->value_label, buf);
}

static void switch_event_cb(lv_event_t *e)
{
	auto *target = static_cast<bool *>(lv_event_get_user_data(e));
	if (!target)
		return;
	lv_obj_t *sw = static_cast<lv_obj_t *>(lv_event_get_target(e));
	*target = lv_obj_has_state(sw, LV_STATE_CHECKED);

	auto *state_label = static_cast<lv_obj_t *>(lv_obj_get_user_data(sw));
	if (state_label)
		lv_label_set_text(state_label, *target ? "Dry R" : "Stereo Wet");
}

static void add_slider_row(lv_obj_t *parent,
						   const char *name,
						   float *target,
						   int32_t min_v,
						   int32_t max_v,
						   float scale,
						   Fmt fmt)
{
	if (g_ui.binding_count >= g_ui.bindings.size())
		return;

	lv_obj_t *row = lv_obj_create(parent);
	lv_obj_remove_style_all(row);
	lv_obj_set_width(row, LV_PCT(100));
	lv_obj_set_height(row, LV_SIZE_CONTENT);
	lv_obj_set_flex_flow(row, LV_FLEX_FLOW_COLUMN);
	lv_obj_set_style_pad_row(row, 8, 0);
	lv_obj_set_style_pad_ver(row, 4, 0);

	lv_obj_t *top = lv_obj_create(row);
	lv_obj_remove_style_all(top);
	lv_obj_set_width(top, LV_PCT(100));
	lv_obj_set_height(top, LV_SIZE_CONTENT);
	lv_obj_set_flex_flow(top, LV_FLEX_FLOW_ROW);
	lv_obj_set_flex_align(top, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);

	lv_obj_t *lbl = lv_label_create(top);
	lv_label_set_text(lbl, name);
	lv_obj_set_style_text_font(lbl, &lv_font_montserrat_14, 0);
	lv_obj_set_style_text_color(lbl, lv_color_hex(kColorMuted), 0);

	int32_t cur = static_cast<int32_t>((*target) * scale + 0.5f);
	if (cur < min_v)
		cur = min_v;
	if (cur > max_v)
		cur = max_v;

	char buf[24];
	format_scaled(buf, sizeof(buf), cur, fmt);

	lv_obj_t *val_lbl = lv_label_create(top);
	lv_label_set_text(val_lbl, buf);
	lv_obj_set_style_text_font(val_lbl, &lv_font_montserrat_20, 0);
	lv_obj_set_style_text_color(val_lbl, lv_color_hex(kColorText), 0);

	lv_obj_t *slider = lv_slider_create(row);
	lv_obj_set_width(slider, LV_PCT(100));
	lv_obj_set_height(slider, 10);
	lv_slider_set_range(slider, min_v, max_v);
	lv_slider_set_value(slider, cur, LV_ANIM_OFF);
	lv_obj_set_ext_click_area(slider, 18);

	lv_obj_set_style_bg_color(slider, lv_color_hex(kColorTrack), LV_PART_MAIN);
	lv_obj_set_style_radius(slider, LV_RADIUS_CIRCLE, LV_PART_MAIN);
	lv_obj_set_style_bg_color(slider, lv_color_hex(kColorAccent), LV_PART_INDICATOR);
	lv_obj_set_style_radius(slider, LV_RADIUS_CIRCLE, LV_PART_INDICATOR);
	lv_obj_set_style_bg_color(slider, lv_color_hex(kColorText), LV_PART_KNOB);
	lv_obj_set_style_border_color(slider, lv_color_hex(kColorAccent), LV_PART_KNOB);
	lv_obj_set_style_border_width(slider, 3, LV_PART_KNOB);
	lv_obj_set_style_pad_all(slider, 8, LV_PART_KNOB);

	SliderBinding &binding = g_ui.bindings[g_ui.binding_count++];
	binding.value_label = val_lbl;
	binding.target = target;
	binding.scale = scale;
	binding.fmt = fmt;

	lv_obj_add_event_cb(slider, slider_event_cb, LV_EVENT_VALUE_CHANGED, &binding);
}

static void add_toggle_row(lv_obj_t *parent, const char *name, bool *target)
{
	lv_obj_t *row = lv_obj_create(parent);
	lv_obj_remove_style_all(row);
	lv_obj_set_width(row, LV_PCT(100));
	lv_obj_set_height(row, LV_SIZE_CONTENT);
	lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
	lv_obj_set_flex_align(row, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
	lv_obj_set_style_pad_top(row, 8, 0);

	lv_obj_t *left = lv_obj_create(row);
	lv_obj_remove_style_all(left);
	lv_obj_set_size(left, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
	lv_obj_set_flex_flow(left, LV_FLEX_FLOW_COLUMN);
	lv_obj_set_style_pad_row(left, 2, 0);

	lv_obj_t *lbl = lv_label_create(left);
	lv_label_set_text(lbl, name);
	lv_obj_set_style_text_font(lbl, &lv_font_montserrat_14, 0);
	lv_obj_set_style_text_color(lbl, lv_color_hex(kColorMuted), 0);

	lv_obj_t *state_lbl = lv_label_create(left);
	lv_label_set_text(state_lbl, *target ? "Dry R" : "Stereo Wet");
	lv_obj_set_style_text_font(state_lbl, &lv_font_montserrat_20, 0);
	lv_obj_set_style_text_color(state_lbl, lv_color_hex(kColorText), 0);

	lv_obj_t *sw = lv_switch_create(row);
	lv_obj_set_size(sw, 60, 32);
	lv_obj_set_style_bg_color(sw, lv_color_hex(kColorTrack), LV_PART_MAIN);
	lv_obj_set_style_bg_color(sw, lv_color_hex(kColorAccent), static_cast<lv_style_selector_t>(LV_PART_INDICATOR) | static_cast<lv_style_selector_t>(LV_STATE_CHECKED));
	lv_obj_set_user_data(sw, state_lbl);
	if (*target)
		lv_obj_add_state(sw, LV_STATE_CHECKED);
	lv_obj_add_event_cb(sw, switch_event_cb, LV_EVENT_VALUE_CHANGED, target);
}

static void update_synth_buttons()
{
	auto cur = static_cast<size_t>(g_ui.synths->current_synth());
	for (size_t i = 0; i < g_ui.synth_btns.size(); ++i) {
		lv_obj_t *btn = g_ui.synth_btns[i];
		if (!btn)
			continue;
		lv_obj_t *lbl = lv_obj_get_child(btn, 0);
		if (i == cur) {
			lv_obj_set_style_bg_color(btn, lv_color_hex(kColorAccent), 0);
			lv_obj_set_style_border_color(btn, lv_color_hex(kColorAccent), 0);
			if (lbl)
				lv_obj_set_style_text_color(lbl, lv_color_hex(kColorAccentText), 0);
		} else {
			lv_obj_set_style_bg_color(btn, lv_color_hex(kColorTrack), 0);
			lv_obj_set_style_border_color(btn, lv_color_hex(kColorBorder), 0);
			if (lbl)
				lv_obj_set_style_text_color(lbl, lv_color_hex(kColorText), 0);
		}
	}
}

static void rebuild_params()
{
	lv_obj_clean(g_ui.params_container);
	g_ui.binding_count = 0;

	auto &s = *g_ui.synths;
	lv_label_set_text(g_ui.synth_title, s.current_synth_name());

	switch (s.current_synth()) {
	case AudioDisplay::SynthController::Passthrough: {
		lv_obj_t *msg = lv_label_create(g_ui.params_container);
		lv_label_set_text(msg, "Direct stereo input -> output\nNo adjustable parameters");
		lv_obj_set_style_text_font(msg, &lv_font_montserrat_20, 0);
		lv_obj_set_style_text_color(msg, lv_color_hex(kColorMuted), 0);
		lv_obj_set_style_text_align(msg, LV_TEXT_ALIGN_CENTER, 0);
		lv_obj_set_width(msg, LV_PCT(100));
		lv_obj_set_style_pad_top(msg, 100, 0);
		break;
	}
	case AudioDisplay::SynthController::DualFMOscillators: {
		auto &p = s.dual_fm();
		add_slider_row(g_ui.params_container, "Ramp Frequency", &p.ramp_freq, 2, 80, 10.0f, Fmt::Dec1Hz);
		add_slider_row(g_ui.params_container, "Modulator Base", &p.mod_base_freq, 10, 200, 1.0f, Fmt::IntHz);
		add_slider_row(g_ui.params_container, "Carrier Base", &p.carrier_base_freq, 10, 200, 1.0f, Fmt::IntHz);
		break;
	}
	case AudioDisplay::SynthController::MonoTriOsc: {
		auto &p = s.sine_tri();
		add_slider_row(g_ui.params_container, "Triangle Freq", &p.tri_freq, 80, 1200, 1.0f, Fmt::IntHz);
		add_slider_row(g_ui.params_container, "Sine Freq", &p.sine_freq, 80, 1600, 1.0f, Fmt::IntHz);
		break;
	}
	case AudioDisplay::SynthController::HarmonicOsc: {
		auto &p = s.harmonic();
		add_slider_row(g_ui.params_container, "Attack", &p.attack_s, 5, 500, 1000.0f, Fmt::MsFromMillis);
		add_slider_row(g_ui.params_container, "Decay", &p.decay_s, 50, 1500, 1000.0f, Fmt::MsFromMillis);
		add_slider_row(g_ui.params_container, "Harmonic Spread", &p.spread, 10, 150, 10.0f, Fmt::Dec1);
		break;
	}
	case AudioDisplay::SynthController::ReverbOsc: {
		auto &p = s.reverb();
		add_slider_row(g_ui.params_container, "Feedback", &p.feedback, 10, 98, 100.0f, Fmt::Dec2);
		add_slider_row(g_ui.params_container, "LP Filter", &p.lp_freq, 1000, 20000, 1.0f, Fmt::IntHz);
		add_slider_row(g_ui.params_container, "Rate", &p.rate_hz, 25, 800, 100.0f, Fmt::Dec2Hz);
		add_slider_row(g_ui.params_container, "Decay", &p.decay_s, 20, 800, 1000.0f, Fmt::MsFromMillis);
		add_toggle_row(g_ui.params_container, "Output Mode", &p.dry_right);
		break;
	}
	case AudioDisplay::SynthController::DualDjembe: {
		auto &p = s.djembes();
		add_slider_row(g_ui.params_container, "Sharpness", &p.sharpness, 10, 100, 100.0f, Fmt::Dec2);
		add_slider_row(g_ui.params_container, "Gain Scale", &p.gain_scale, 10, 150, 100.0f, Fmt::Dec2);
		add_slider_row(g_ui.params_container, "Strike Scale", &p.strike_scale, 10, 120, 100.0f, Fmt::Dec2);
		add_slider_row(g_ui.params_container, "Tempo", &p.tempo_scale, 40, 250, 100.0f, Fmt::Dec2Mul);
		break;
	}
	default:
		break;
	}
}

static void synth_btn_cb(lv_event_t *e)
{
	auto idx = reinterpret_cast<uintptr_t>(lv_event_get_user_data(e));
	if (!g_ui.synths)
		return;
	auto target = static_cast<AudioDisplay::SynthController::Synths>(idx);
	if (target == g_ui.synths->current_synth())
		return;

	g_ui.synths->select_synth(target);
	if (g_ui.on_synth_changed)
		g_ui.on_synth_changed();
	audio_ui_sync_synth();
}

} // namespace

void audio_ui_init(AudioDisplay::SynthController &synths, std::function<void()> on_synth_changed)
{
	g_ui.synths = &synths;
	g_ui.on_synth_changed = std::move(on_synth_changed);

	lv_obj_t *scr = lv_screen_active();
	lv_obj_set_style_bg_color(scr, lv_color_hex(kColorBg), 0);
	lv_obj_set_style_bg_opa(scr, LV_OPA_COVER, 0);
	lv_obj_set_style_pad_all(scr, 16, 0);
	lv_obj_set_style_pad_row(scr, 12, 0);
	lv_obj_set_flex_flow(scr, LV_FLEX_FLOW_COLUMN);
	lv_obj_set_scrollable(scr, false);

	// 1. Header bar
	lv_obj_t *header = lv_obj_create(scr);
	lv_obj_remove_style_all(header);
	lv_obj_set_width(header, LV_PCT(100));
	lv_obj_set_height(header, 56);
	lv_obj_set_flex_flow(header, LV_FLEX_FLOW_ROW);
	lv_obj_set_flex_align(header, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);

	lv_obj_t *title_col = lv_obj_create(header);
	lv_obj_remove_style_all(title_col);
	lv_obj_set_size(title_col, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
	lv_obj_set_flex_flow(title_col, LV_FLEX_FLOW_COLUMN);
	lv_obj_set_style_pad_row(title_col, 2, 0);

	lv_obj_t *app_title = lv_label_create(title_col);
	lv_label_set_text(app_title, "AUDIO DISPLAY");
	lv_obj_set_style_text_font(app_title, &lv_font_montserrat_20, 0);
	lv_obj_set_style_text_color(app_title, lv_color_hex(kColorText), 0);

	lv_obj_t *subtitle = lv_label_create(title_col);
	lv_label_set_text(subtitle, "48 kHz  24-bit");
	lv_obj_set_style_text_font(subtitle, &lv_font_montserrat_14, 0);
	lv_obj_set_style_text_color(subtitle, lv_color_hex(kColorMuted), 0);

	lv_obj_t *pill = lv_obj_create(header);
	style_card(pill, 6, 12);
	lv_obj_set_size(pill, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
	lv_obj_set_style_radius(pill, LV_RADIUS_CIRCLE, 0);
	g_ui.cpu_pill_label = lv_label_create(pill);
	lv_label_set_text(g_ui.cpu_pill_label, "CPU 0%");
	lv_obj_set_style_text_font(g_ui.cpu_pill_label, &lv_font_montserrat_14, 0);
	lv_obj_set_style_text_color(g_ui.cpu_pill_label, lv_color_hex(kColorGreen), 0);

	// 2. CPU Load card
	lv_obj_t *load_card = lv_obj_create(scr);
	style_card(load_card, 10, 14);
	lv_obj_set_width(load_card, LV_PCT(100));
	lv_obj_set_height(load_card, 58);
	lv_obj_set_flex_flow(load_card, LV_FLEX_FLOW_COLUMN);
	lv_obj_set_style_pad_row(load_card, 8, 0);

	lv_obj_t *load_row = lv_obj_create(load_card);
	lv_obj_remove_style_all(load_row);
	lv_obj_set_width(load_row, LV_PCT(100));
	lv_obj_set_height(load_row, LV_SIZE_CONTENT);
	lv_obj_set_flex_flow(load_row, LV_FLEX_FLOW_ROW);
	lv_obj_set_flex_align(load_row, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);

	lv_obj_t *load_lbl = lv_label_create(load_row);
	lv_label_set_text(load_lbl, "DSP Load");
	lv_obj_set_style_text_font(load_lbl, &lv_font_montserrat_14, 0);
	lv_obj_set_style_text_color(load_lbl, lv_color_hex(kColorMuted), 0);

	g_ui.load_pct_label = lv_label_create(load_row);
	lv_label_set_text(g_ui.load_pct_label, "0%");
	lv_obj_set_style_text_font(g_ui.load_pct_label, &lv_font_montserrat_14, 0);
	lv_obj_set_style_text_color(g_ui.load_pct_label, lv_color_hex(kColorText), 0);

	g_ui.load_bar = lv_bar_create(load_card);
	lv_obj_set_width(g_ui.load_bar, LV_PCT(100));
	lv_obj_set_height(g_ui.load_bar, 8);
	lv_bar_set_range(g_ui.load_bar, 0, 100);
	lv_bar_set_value(g_ui.load_bar, 0, LV_ANIM_OFF);
	lv_obj_set_style_bg_color(g_ui.load_bar, lv_color_hex(kColorTrack), LV_PART_MAIN);
	lv_obj_set_style_bg_color(g_ui.load_bar, lv_color_hex(kColorGreen), LV_PART_INDICATOR);

	// 3. Synth selector card (3x2 grid)
	lv_obj_t *grid_card = lv_obj_create(scr);
	style_card(grid_card, 12, 12);
	lv_obj_set_width(grid_card, LV_PCT(100));
	lv_obj_set_height(grid_card, 132);
	lv_obj_set_flex_flow(grid_card, LV_FLEX_FLOW_ROW_WRAP);
	lv_obj_set_flex_align(grid_card, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_SPACE_BETWEEN);
	lv_obj_set_style_pad_column(grid_card, 8, 0);
	lv_obj_set_style_pad_row(grid_card, 8, 0);

	for (size_t i = 0; i < AudioDisplay::SynthController::NumSynths; ++i) {
		lv_obj_t *btn = lv_button_create(grid_card);
		lv_obj_set_size(btn, 136, 48);
		lv_obj_set_style_radius(btn, 10, 0);
		lv_obj_set_style_border_width(btn, 1, 0);
		lv_obj_set_style_shadow_width(btn, 0, 0);

		lv_obj_t *lbl = lv_label_create(btn);
		lv_label_set_text(lbl, AudioDisplay::SynthController::short_names[i]);
		lv_obj_set_style_text_font(lbl, &lv_font_montserrat_14, 0);
		lv_obj_center(lbl);

		lv_obj_add_event_cb(btn, synth_btn_cb, LV_EVENT_CLICKED, reinterpret_cast<void *>(static_cast<uintptr_t>(i)));
		g_ui.synth_btns[i] = btn;
	}

	// 4. Active synth parameters card
	lv_obj_t *param_card = lv_obj_create(scr);
	style_card(param_card, 16, 16);
	lv_obj_set_width(param_card, LV_PCT(100));
	lv_obj_set_flex_grow(param_card, 1);
	lv_obj_set_flex_flow(param_card, LV_FLEX_FLOW_COLUMN);
	lv_obj_set_style_pad_row(param_card, 12, 0);

	g_ui.synth_title = lv_label_create(param_card);
	lv_label_set_text(g_ui.synth_title, synths.current_synth_name());
	lv_obj_set_style_text_font(g_ui.synth_title, &lv_font_montserrat_24, 0);
	lv_obj_set_style_text_color(g_ui.synth_title, lv_color_hex(kColorText), 0);

	g_ui.params_container = lv_obj_create(param_card);
	lv_obj_remove_style_all(g_ui.params_container);
	lv_obj_set_width(g_ui.params_container, LV_PCT(100));
	lv_obj_set_flex_grow(g_ui.params_container, 1);
	lv_obj_set_flex_flow(g_ui.params_container, LV_FLEX_FLOW_COLUMN);
	lv_obj_set_style_pad_row(g_ui.params_container, 14, 0);

	// 5. Footer hint
	lv_obj_t *footer = lv_label_create(scr);
	lv_label_set_text(footer, "USER1 button or tap grid to switch synth");
	lv_obj_set_width(footer, LV_PCT(100));
	lv_obj_set_style_text_align(footer, LV_TEXT_ALIGN_CENTER, 0);
	lv_obj_set_style_text_font(footer, &lv_font_montserrat_14, 0);
	lv_obj_set_style_text_color(footer, lv_color_hex(kColorFooter), 0);

	audio_ui_sync_synth();
}

void audio_ui_sync_synth()
{
	if (!g_ui.synths)
		return;
	update_synth_buttons();
	rebuild_params();
}

void audio_ui_set_cpu_load(uint32_t load_pct)
{
	if (load_pct > 100)
		load_pct = 100;

	uint32_t color = kColorGreen;
	if (load_pct >= 85)
		color = kColorRed;
	else if (load_pct >= 60)
		color = kColorAmber;

	char buf[16];
	lv_snprintf(buf, sizeof(buf), "CPU %lu%%", (unsigned long)load_pct);
	if (g_ui.cpu_pill_label) {
		lv_label_set_text(g_ui.cpu_pill_label, buf);
		lv_obj_set_style_text_color(g_ui.cpu_pill_label, lv_color_hex(color), 0);
	}

	lv_snprintf(buf, sizeof(buf), "%lu%%", (unsigned long)load_pct);
	if (g_ui.load_pct_label)
		lv_label_set_text(g_ui.load_pct_label, buf);

	if (g_ui.load_bar) {
		lv_bar_set_value(g_ui.load_bar, static_cast<int32_t>(load_pct), LV_ANIM_OFF);
		lv_obj_set_style_bg_color(g_ui.load_bar, lv_color_hex(color), LV_PART_INDICATOR);
	}
}
