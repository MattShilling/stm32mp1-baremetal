#include "audio_stream.hh"
#include "audio_ui.hh"
#include "drivers/uart.hh"
#include "drv/interrupt.hh"
#include "drv/pmic.hh"
#include "ft6x06.h"
extern "C" {
#include "lcd.h"
}
#include "lvgl.h"
#include "register_access.hh"
#include "stm32disco_buttons_conf.hh"
#include "stm32mp1xx_hal.h"
#include "synths.hh"

using namespace STM32MP1Disco;

namespace
{

constexpr int32_t H_RES = 480;
constexpr int32_t V_RES = 800;
constexpr uint16_t TP_INT_PIN = GPIO_PIN_2;
constexpr uint16_t TP_I2C_ADDR = 0x70;
constexpr uint32_t kLoadUpdateTicks = 50; // 50 * 5ms = 250ms

__attribute__((section(".RAM2"))) static uint32_t fb_1[H_RES * V_RES];
__attribute__((section(".RAM2"))) static uint32_t fb_2[H_RES * V_RES];

TIM_HandleTypeDef htim2{};
AudioStream *g_audio_stream = nullptr;
volatile uint8_t g_run_lv_task_handler = 0;
volatile uint8_t g_touched = 0;
volatile uint32_t g_tick_counter = 0;

void GPIO_Init()
{
	GPIO_InitTypeDef GPIO_InitStruct = {0};

	__HAL_RCC_GPIOD_CLK_ENABLE();
	__HAL_RCC_GPIOF_CLK_ENABLE();

	// Touch panel interrupt only. Do NOT configure PA13/PA14 as outputs (User1/User2 buttons).
	GPIO_InitStruct.Pin = TP_INT_PIN;
	GPIO_InitStruct.Mode = GPIO_MODE_IT_FALLING;
	GPIO_InitStruct.Pull = GPIO_PULLUP;
	GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
	HAL_GPIO_Init(GPIOF, &GPIO_InitStruct);

	// Priority 3: lower than audio DMA1_Stream0/1 (priority 1, subpri 1)
	mdrivlib::InterruptManager::registerISR(EXTI2_IRQn, 3, 0, [] {
		g_touched = 1;
		__HAL_GPIO_EXTI_CLEAR_FALLING_IT(TP_INT_PIN);
	});
}

void TIM2_Init()
{
	__HAL_RCC_TIM2_CLK_ENABLE();

	TIM_ClockConfigTypeDef sClockSourceConfig = {0};
	TIM_MasterConfigTypeDef sMasterConfig = {0};

	htim2.Instance = TIM2;
	htim2.Init.Prescaler = 20814;
	htim2.Init.CounterMode = TIM_COUNTERMODE_UP;
	htim2.Init.Period = 50;
	htim2.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
	htim2.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_ENABLE;
	if (HAL_TIM_Base_Init(&htim2) != HAL_OK)
		Error_Handler();

	sClockSourceConfig.ClockSource = TIM_CLOCKSOURCE_INTERNAL;
	if (HAL_TIM_ConfigClockSource(&htim2, &sClockSourceConfig) != HAL_OK)
		Error_Handler();

	sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
	sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
	if (HAL_TIMEx_MasterConfigSynchronization(&htim2, &sMasterConfig) != HAL_OK)
		Error_Handler();

	// Priority 3: lower than audio DMA1_Stream0/1 (priority 1, subpri 1)
	mdrivlib::InterruptManager::registerISR(TIM2_IRQn, 3, 0, [] {
		g_run_lv_task_handler = 1;
		g_tick_counter++;
		lv_tick_inc(5);
		__HAL_TIM_CLEAR_IT(&htim2, TIM_IT_UPDATE);
	});
}

void flush_cb(lv_display_t *display, const lv_area_t *area, uint8_t *px_map)
{
	if (area->x2 < 0 || area->y2 < 0 || area->x1 > H_RES - 1 || area->y1 > V_RES - 1) {
		lv_display_flush_ready(display);
		return;
	}

	Set_Framebuffer(reinterpret_cast<uint32_t>(px_map));
	lv_display_flush_ready(display);
}

void input_read_cb(lv_indev_t * /*indev*/, lv_indev_data_t *data)
{
	if (g_touched) {
		g_touched = 0;
		if (ft6x06_TS_DetectTouch(TP_I2C_ADDR)) {
			uint16_t x = 0;
			uint16_t y = 0;
			ft6x06_TS_GetXY(TP_I2C_ADDR, &x, &y);
			if (x >= H_RES)
				x = H_RES - 1;
			if (y >= V_RES)
				y = V_RES - 1;
			data->point.x = static_cast<int32_t>(x);
			data->point.y = static_cast<int32_t>(y);
			data->state = LV_INDEV_STATE_PRESSED;
			return;
		}
	}
	data->state = LV_INDEV_STATE_RELEASED;
}

} // namespace

namespace mdrivlib
{
using IWDG2_KR = RegisterBits<ReadWrite, IWDG2_BASE + offsetof(IWDG_TypeDef, KR), 0xAAAA>;
} // namespace mdrivlib

// FT6x06 touch panel IO callbacks sharing AudioStream's I2C1 peripheral
extern "C" {
void TS_IO_Init(void) {}

void TS_IO_Write(uint8_t Addr, uint8_t Reg, uint8_t Value)
{
	if (g_audio_stream)
		g_audio_stream->get_i2c().mem_write(Addr, Reg, I2C_MEMADD_SIZE_8BIT, &Value, 1);
}

uint8_t TS_IO_Read(uint8_t Addr, uint8_t Reg)
{
	uint8_t data = 0;
	if (g_audio_stream)
		g_audio_stream->get_i2c().mem_read(Addr, Reg, I2C_MEMADD_SIZE_8BIT, &data, 1);
	return data;
}

uint16_t TS_IO_ReadMultiple(uint8_t Addr, uint8_t Reg, uint8_t *Buffer, uint16_t Length)
{
	if (g_audio_stream)
		g_audio_stream->get_i2c().mem_read(Addr, Reg, I2C_MEMADD_SIZE_8BIT, Buffer, Length);
	return 0;
}

void TS_IO_Delay(uint32_t Delay) { HAL_Delay(Delay); }

void Error_Handler()
{
	while (true) {
	}
}

void aux_core_main() {}
}

int main()
{
	STPMIC1 pmic{I2C4};
	pmic.setup_ldo1();

	HAL_Init();
	HAL_Delay(1);
	GPIO_Init();

	Uart<UART4_BASE> uart;
	uart.writeln("\r\n\r\nStarting Audio Display");

	User1Button button1;
	AudioDisplay::SynthController synths(AudioDisplay::SynthController::HarmonicOsc);

	// AudioStream initializes I2C1, SAI2, PLL3, and CS42L51 codec first.
	AudioStream audio;
	g_audio_stream = &audio;
	audio.start(synths.get_current_process());

	// Initialize MIPI-DSI portrait LCD and touch panel on the shared I2C1 bus.
	LCD_Init(OTM8009A_ORIENTATION_PORTRAIT, reinterpret_cast<uint32_t>(fb_1));
	ft6x06_Init(TP_I2C_ADDR);

	lv_init();

	lv_display_t *disp = lv_display_create(H_RES, V_RES);
	lv_display_set_color_format(disp, LV_COLOR_FORMAT_XRGB8888);
	lv_display_set_flush_cb(disp, flush_cb);
	lv_display_set_buffers(disp, fb_1, fb_2, sizeof(fb_1), LV_DISPLAY_RENDER_MODE_DIRECT);

	lv_indev_t *indev = lv_indev_create();
	lv_indev_set_type(indev, LV_INDEV_TYPE_POINTER);
	lv_indev_set_read_cb(indev, input_read_cb);

	audio_ui_init(synths, [&] {
		audio.set_process_function(synths.get_current_process());
		uart.write("Using Synth: ");
		uart.writeln(synths.current_synth_name());
	});

	TIM2_Init();
	HAL_TIM_Base_Start_IT(&htim2);

	uint32_t last_load_tick = 0;

	while (true) {
		mdrivlib::IWDG2_KR::set();

		button1.update();
		if (button1.is_just_pressed()) {
			synths.next_synth();
			audio.set_process_function(synths.get_current_process());
			audio_ui_sync_synth();
			uart.write("Using Synth: ");
			uart.writeln(synths.current_synth_name());
		}

		if (g_run_lv_task_handler) {
			g_run_lv_task_handler = 0;
			lv_timer_handler();
		}

		uint32_t now = g_tick_counter;
		if (now - last_load_tick >= kLoadUpdateTicks) {
			last_load_tick = now;
			audio_ui_set_cpu_load(audio.get_load_measurement());
		}
	}
}
