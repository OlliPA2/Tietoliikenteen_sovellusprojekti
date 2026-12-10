/*
 * Copyright (c) 2023 Nordic Semiconductor ASA
 *
 * SPDX-License-Identifier: LicenseRef-Nordic-5-Clause
 */

#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include <zephyr/bluetooth/bluetooth.h>
#include <zephyr/bluetooth/gap.h>
#include <zephyr/bluetooth/uuid.h>
#include <zephyr/bluetooth/conn.h>
#include <dk_buttons_and_leds.h>
#include "my_lbs.h"
#include "adc.h"

static const struct bt_le_adv_param *adv_param = BT_LE_ADV_PARAM(
	(BT_LE_ADV_OPT_CONN |
	 BT_LE_ADV_OPT_USE_IDENTITY), /* Connectable advertising and use identity address */
	800, /* Min Advertising Interval 500ms (800*0.625ms) */
	801, /* Max Advertising Interval 500.625ms (801*0.625ms) */
	NULL); /* Set to NULL for undirected advertising */

LOG_MODULE_REGISTER(Lesson4_Exercise2, LOG_LEVEL_INF);

#define DEVICE_NAME CONFIG_BT_DEVICE_NAME
#define DEVICE_NAME_LEN (sizeof(DEVICE_NAME) - 1)

#define RUN_STATUS_LED DK_LED1
#define CON_STATUS_LED DK_LED2
#define USER_LED DK_LED3

#define USER_BUTTON DK_BTN1_MSK
#define SUUNTA_BTN DK_BTN2_MSK
#define MITTAUS_BTN DK_BTN3_MSK

#define STACKSIZE 1024
#define PRIORITY 7

#define RUN_LED_BLINK_INTERVAL 1000
/* STEP 17 - Define the interval at which you want to send data at */
#define NOTIFY_INTERVAL         50
static bool app_button_state;
static struct k_work adv_work;
/* STEP 15 - Define the data you want to stream over Bluetooth LE */
static uint32_t app_sensor_value = 100;
static bool app_button_state;
static int mittaus_suunta = 0;
/* Napin 3 käsittelijä asettaa lipun, lähetyssäie tarkistaa sen */
static volatile bool mittaus_pyydetty = false;

static const struct bt_data ad[] = {
	BT_DATA_BYTES(BT_DATA_FLAGS, (BT_LE_AD_GENERAL | BT_LE_AD_NO_BREDR)),
	BT_DATA(BT_DATA_NAME_COMPLETE, DEVICE_NAME, DEVICE_NAME_LEN),

};

static const struct bt_data sd[] = {
	BT_DATA_BYTES(BT_DATA_UUID128_ALL, BT_UUID_LBS_VAL),
};

static void adv_work_handler(struct k_work *work)
{
	int err = bt_le_adv_start(adv_param, ad, ARRAY_SIZE(ad), sd, ARRAY_SIZE(sd));

	if (err) {
		printk("Advertising failed to start (err %d)\n", err);
		return;
	}

	printk("Advertising successfully started\n");
}
static void advertising_start(void)
{
	k_work_submit(&adv_work);
}
static void recycled_cb(void)
{
	printk("Connection object available from previous conn. Disconnect is complete!\n");
	advertising_start();
}

/* STEP 16 - Define a function to simulate the data */
static void simulate_data(void)
{
	app_sensor_value++;
	if (app_sensor_value == 200) {
		app_sensor_value = 100;
	}
}
static void app_led_cb(bool led_state)
{
	dk_set_led(USER_LED, led_state);
}

static bool app_button_cb(void)
{
	return app_button_state;
}

/* STEP 18.1 - Define the thread function  */
void send_data_thread(void)
{
	if (initializeADC() != 0) {
		printk("ADC init failed\n");
		return;
	}

	while (1) {
		if (mittaus_pyydetty) {
			for (int i = 0; i < 100; i++) {
				struct Measurement m = readADCValue();
				struct sensor_packet data = {
					.x = m.x,
					.y = m.y,
					.z = m.z,
					.suunta = mittaus_suunta,
				};

				int err = my_lbs_send_sensor_notify_oma(data);

				if (err) {
					printk("Mittaus %d: notify err %d\n", i, err);
				}
				printk("%d\n", i);
				k_sleep(K_MSEC(NOTIFY_INTERVAL));
			}
			printk("100 mittausta kasitelty\n");
			mittaus_pyydetty = false;
		}
		/* Tarkistetaan lippu 50 ms välein */
		k_sleep(K_MSEC(50));
	}
}
static struct my_lbs_cb app_callbacks = {
	.led_cb = app_led_cb,
	.button_cb = app_button_cb,
};

static void button_changed(uint32_t button_state, uint32_t has_changed)
{
	if ((has_changed & SUUNTA_BTN) && (button_state & SUUNTA_BTN)) {
		printk("SUUNTA_BTN pressed.\n");
		mittaus_suunta++;

		if (mittaus_suunta > 6) {
			mittaus_suunta = 1;
		}

		if (mittaus_suunta == 1){
			printk("Suunta: x\n");
		}else if (mittaus_suunta == 2){
			printk("Suunta: y\n");
		}else if (mittaus_suunta == 3){
			printk("Suunta: z\n");
		}else if (mittaus_suunta == 4){
			printk("Suunta: -x\n");
		}else if (mittaus_suunta == 5){
			printk("Suunta: -y\n");
		}else if (mittaus_suunta == 6){
			printk("Suunta: -z\n");
		}
		uint32_t suunta_button_state = button_state & SUUNTA_BTN;
		my_lbs_send_button_state_indicate(suunta_button_state);
		app_button_state = suunta_button_state ? true : false;
	}

	if ((has_changed & MITTAUS_BTN) && (button_state & MITTAUS_BTN)) {
		printk("MITTAUS_BTN pressed.\n");
		uint32_t mittaus_button_state = button_state & MITTAUS_BTN;
		my_lbs_send_button_state_indicate(mittaus_button_state);
		app_button_state = mittaus_button_state ? true : false;
		mittaus_pyydetty = true;   /* herättää lähetyssäikeen */
	}
}
static void on_connected(struct bt_conn *conn, uint8_t err)
{
	if (err) {
		printk("Connection failed (err %u)\n", err);
		return;
	}

	printk("Connected\n");

	dk_set_led_on(CON_STATUS_LED);
}

static void on_disconnected(struct bt_conn *conn, uint8_t reason)
{
	printk("Disconnected (reason %u)\n", reason);

	dk_set_led_off(CON_STATUS_LED);
}

struct bt_conn_cb connection_callbacks = {
	.connected = on_connected,
	.disconnected = on_disconnected,
	.recycled = recycled_cb,
};

static int init_button(void)
{
	int err;

	err = dk_buttons_init(button_changed);
	if (err) {
		printk("Cannot init buttons (err: %d)\n", err);
	}

	return err;
}

int main(void)
{
	int blink_status = 0;
	int err;

	LOG_INF("Starting Lesson 4 - Exercise 2 \n");

	err = dk_leds_init();
	if (err) {
		LOG_ERR("LEDs init failed (err %d)\n", err);
		return -1;
	}

	err = init_button();
	if (err) {
		printk("Button init failed (err %d)\n", err);
		return -1;
	}

	err = bt_enable(NULL);
	if (err) {
		LOG_ERR("Bluetooth init failed (err %d)\n", err);
		return -1;
	}
	bt_conn_cb_register(&connection_callbacks);

	err = my_lbs_init(&app_callbacks);
	if (err) {
		printk("Failed to init LBS (err:%d)\n", err);
		return -1;
	}
	LOG_INF("Bluetooth initialized\n");
	k_work_init(&adv_work, adv_work_handler);
	advertising_start();
	for (;;) {
		struct Measurement m = readADCValue();
		//printk("x = %d, y = %d, z = %d\n", m.x, m.y, m.z);

		dk_set_led(RUN_STATUS_LED, (++blink_status) % 2);
		k_sleep(K_MSEC(RUN_LED_BLINK_INTERVAL));
	}
}

/* STEP 18.2 - Define and initialize a thread to send data periodically */
K_THREAD_DEFINE(send_data_thread_id, STACKSIZE, send_data_thread, NULL, NULL,
		NULL, PRIORITY, 0, 0);