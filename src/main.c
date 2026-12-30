// Підрахунок переривань від кнопки БЕЗ debounce

#include <stdio.h>
#include <stdint.h>

#include "driver/gpio.h"
#include "esp_intr_alloc.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static const char *TAG = "no-debounce";

#define BTN_GPIO GPIO_NUM_0 // Вбудована кнопка BOOT

static volatile uint32_t irq_count = 0;

// Обробник апаратного переривання (ISR) від кнопки
static void IRAM_ATTR gpio_isr_handler(void *arg)
{
	(void)arg;
	irq_count = irq_count + 1;
}

// Налаштування піна кнопки та служби переривань GPIO
static void setup_button_irq(void)
{
	gpio_config_t io = {
		.pin_bit_mask = 1ULL << BTN_GPIO,
		.mode = GPIO_MODE_INPUT,
		.pull_up_en = GPIO_PULLUP_ENABLE,
		.pull_down_en = GPIO_PULLDOWN_DISABLE,
		.intr_type = GPIO_INTR_NEGEDGE,
	};
	ESP_ERROR_CHECK(gpio_config(&io));
	ESP_ERROR_CHECK(gpio_install_isr_service(ESP_INTR_FLAG_IRAM));
	ESP_ERROR_CHECK(gpio_isr_handler_add(BTN_GPIO, gpio_isr_handler, NULL));
}

// Виводимо лічильник у лог, якщо він змінився
static void log_count_if_changed(void)
{
	static uint32_t last_count = 0;
	uint32_t count = irq_count;

	if (count == last_count)
	{
		return;
	}

	ESP_LOGI(TAG, "interrupts: %lu (+%lu)",
			 (unsigned long)count,
			 (unsigned long)(count - last_count));
	last_count = count;
}

// Головна точка входу в програму

void app_main(void)
{
	setup_button_irq();

	ESP_LOGI(TAG, "ready: BTN%d", (int)BTN_GPIO);

	while (1)
	{
		log_count_if_changed();
		vTaskDelay(pdMS_TO_TICKS(10));
	}
}