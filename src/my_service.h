#ifndef MY_SERVICE_H_
#define MY_SERVICE_H_

#include <stdint.h>
#include <zephyr/bluetooth/uuid.h>

/*
 * Custom 128-bit UUIDs. Generate your own (e.g. `uuidgen`) for a real product.
 *
 *   Service       : 0000a000-1212-efde-1523-785feabcd123
 *   Message  char : 0000a001-1212-efde-1523-785feabcd123  (read, UTF-8 string)
 *   Button   char : 0000a002-1212-efde-1523-785feabcd123  (read, uint8 0/1)
 */
#define BT_UUID_MY_SERVICE_VAL \
	BT_UUID_128_ENCODE(0x0000a000, 0x1212, 0xefde, 0x1523, 0x785feabcd123)
#define BT_UUID_MY_MESSAGE_VAL \
	BT_UUID_128_ENCODE(0x0000a001, 0x1212, 0xefde, 0x1523, 0x785feabcd123)
#define BT_UUID_MY_BUTTON_VAL \
	BT_UUID_128_ENCODE(0x0000a002, 0x1212, 0xefde, 0x1523, 0x785feabcd123)

#define BT_UUID_MY_SERVICE BT_UUID_DECLARE_128(BT_UUID_MY_SERVICE_VAL)
#define BT_UUID_MY_MESSAGE BT_UUID_DECLARE_128(BT_UUID_MY_MESSAGE_VAL)
#define BT_UUID_MY_BUTTON  BT_UUID_DECLARE_128(BT_UUID_MY_BUTTON_VAL)

/* The application calls this whenever the button changes, so the next
 * read of the Button characteristic returns the latest value.
 */
void my_service_set_button(uint8_t pressed);

#endif /* MY_SERVICE_H_ */
