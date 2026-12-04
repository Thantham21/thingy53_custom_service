/*
 * Custom GATT service with two read-only ("get") characteristics.
 *
 * The service is registered at build time by BT_GATT_SERVICE_DEFINE, so
 * there is no init function to call: it is visible as soon as Bluetooth
 * is enabled.
 */
#include <string.h>
#include <zephyr/sys/printk.h>
#include <zephyr/bluetooth/gatt.h>

#include "my_service.h"

/* Characteristic 1: a fixed text message. */
static const char message[] = "Hello from Thingy:53";

/* Characteristic 2: the current button state, updated by main.c. */
static uint8_t button_state;

void my_service_set_button(uint8_t pressed)
{
	button_state = pressed;
}

/* Read callback for the message. bt_gatt_attr_read() copies the value into
 * the response and handles 'offset' for long reads.
 */
static ssize_t read_message(struct bt_conn *conn, const struct bt_gatt_attr *attr,
			    void *buf, uint16_t len, uint16_t offset)
{
	printk("Message read\n");
	return bt_gatt_attr_read(conn, attr, buf, len, offset,
				 message, strlen(message));
}

/* Read callback for the button. The value is read at the moment the phone
 * asks for it, so it is always current.
 */
static ssize_t read_button(struct bt_conn *conn, const struct bt_gatt_attr *attr,
			   void *buf, uint16_t len, uint16_t offset)
{
	printk("Button read: %u\n", button_state);
	return bt_gatt_attr_read(conn, attr, buf, len, offset,
				 &button_state, sizeof(button_state));
}

BT_GATT_SERVICE_DEFINE(my_svc,
	BT_GATT_PRIMARY_SERVICE(BT_UUID_MY_SERVICE),

	BT_GATT_CHARACTERISTIC(BT_UUID_MY_MESSAGE,
			       BT_GATT_CHRC_READ,   /* properties: what the client may do   */
			       BT_GATT_PERM_READ,   /* permissions: no pairing required     */
			       read_message, NULL,  /* read callback, no write callback     */
			       NULL),
	BT_GATT_CUD("Message", BT_GATT_PERM_READ),  /* human-readable name in the app */

	BT_GATT_CHARACTERISTIC(BT_UUID_MY_BUTTON,
			       BT_GATT_CHRC_READ,
			       BT_GATT_PERM_READ,
			       read_button, NULL,
			       NULL),
	BT_GATT_CUD("Button", BT_GATT_PERM_READ),
);
