/*
 * Copyright (c) 2024 Nordic Semiconductor ASA
 * SPDX-License-Identifier: Apache-2.0
 *
 * Multiple UART Logging Backends - nRF54L15-DK
 * Based on Zephyr's log_backend_uart test
 */

#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include <zephyr/logging/log_backend.h>
#include <zephyr/logging/log_ctrl.h>
#include <zephyr/drivers/gpio.h>

LOG_MODULE_REGISTER(main, LOG_LEVEL_INF);

/* Button configuration */
#define SW0_NODE DT_ALIAS(sw0)
#define SW1_NODE DT_ALIAS(sw1)

static const struct gpio_dt_spec button0 = GPIO_DT_SPEC_GET(SW0_NODE, gpios);
static const struct gpio_dt_spec button1 = GPIO_DT_SPEC_GET(SW1_NODE, gpios);
static struct gpio_callback button0_cb_data;
static struct gpio_callback button1_cb_data;

static const struct log_backend *uart0_backend;
static const struct log_backend *uart1_backend;

static struct k_work switch_to_uart0_work;
static struct k_work switch_to_uart1_work;

static void switch_to_uart0_handler(struct k_work *work)
{
	ARG_UNUSED(work);

	if (uart1_backend && log_backend_is_active(uart1_backend)) {
		log_backend_disable(uart1_backend);
	}
	if (uart0_backend && !log_backend_is_active(uart0_backend)) {
		log_backend_enable(uart0_backend, uart0_backend->cb->ctx, CONFIG_LOG_MAX_LEVEL);
	}
	LOG_INF("Switched to UART0 (uart20)");
}

static void switch_to_uart1_handler(struct k_work *work)
{
	ARG_UNUSED(work);

	if (uart0_backend && log_backend_is_active(uart0_backend)) {
		log_backend_disable(uart0_backend);
	}
	if (uart1_backend && !log_backend_is_active(uart1_backend)) {
		log_backend_enable(uart1_backend, uart1_backend->cb->ctx, CONFIG_LOG_MAX_LEVEL);
	}
	LOG_INF("Switched to UART1 (uart30)");
}

static void button0_pressed(const struct device *dev, struct gpio_callback *cb, uint32_t pins)
{
	k_work_submit(&switch_to_uart0_work);
}

static void button1_pressed(const struct device *dev, struct gpio_callback *cb, uint32_t pins)
{
	k_work_submit(&switch_to_uart1_work);
}

static int init_buttons(void)
{
	int ret;

	if (!gpio_is_ready_dt(&button0) || !gpio_is_ready_dt(&button1)) {
		return -ENODEV;
	}

	ret = gpio_pin_configure_dt(&button0, GPIO_INPUT);
	if (ret < 0) return ret;

	ret = gpio_pin_interrupt_configure_dt(&button0, GPIO_INT_EDGE_TO_ACTIVE);
	if (ret < 0) return ret;

	gpio_init_callback(&button0_cb_data, button0_pressed, BIT(button0.pin));
	gpio_add_callback(button0.port, &button0_cb_data);

	ret = gpio_pin_configure_dt(&button1, GPIO_INPUT);
	if (ret < 0) return ret;

	ret = gpio_pin_interrupt_configure_dt(&button1, GPIO_INT_EDGE_TO_ACTIVE);
	if (ret < 0) return ret;

	gpio_init_callback(&button1_cb_data, button1_pressed, BIT(button1.pin));
	gpio_add_callback(button1.port, &button1_cb_data);

	return 0;
}

int main(void)
{
	int backend_count = log_backend_count_get();
	int counter = 0;

	k_work_init(&switch_to_uart0_work, switch_to_uart0_handler);
	k_work_init(&switch_to_uart1_work, switch_to_uart1_handler);

	LOG_INF("=== Multiple UART Log Backend Demo ===");
	LOG_INF("Backend count: %d", backend_count);

	/* List all backends */
	for (int i = 0; i < backend_count; i++) {
		const struct log_backend *be = log_backend_get(i);
		if (be) {
			LOG_INF("Backend[%d]: %s (active=%d)", i, be->name,
				log_backend_is_active(be));
		}
	}

	/* Find our UART backends */
	uart0_backend = log_backend_get_by_name("log_backend_uart0");
	uart1_backend = log_backend_get_by_name("log_backend_uart1");

	LOG_INF("uart0_backend: %s", uart0_backend ? uart0_backend->name : "NULL");
	LOG_INF("uart1_backend: %s", uart1_backend ? uart1_backend->name : "NULL");

	/* Initialize buttons */
	if (init_buttons() == 0) {
		LOG_INF("Buttons initialized");
		LOG_INF("Button 0 -> UART0, Button 1 -> UART1");
	}

	/* Disable uart1 backend initially - output only to uart0 */
	if (uart1_backend && log_backend_is_active(uart1_backend)) {
		log_backend_disable(uart1_backend);
		LOG_INF("Disabled uart1 backend, logging to uart0 only");
	}

	/* Periodic log messages */
	while (1) {
		LOG_INF("Log message #%d", counter++);
		k_sleep(K_SECONDS(2));
	}

	return 0;
}
