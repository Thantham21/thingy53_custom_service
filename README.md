# Thingy:53 custom GATT service demo

A minimal Bluetooth LE peripheral with **one custom service and two read ("get") characteristics**.

- Project setup and the Thingy:53 board files come from `nrf/samples/bluetooth/peripheral_lbs`. The LED Button Service itself is removed.
- The custom service pattern (`BT_GATT_SERVICE_DEFINE`) comes from `zephyr/samples/bluetooth/peripheral`. Its standard services (Heart Rate, Battery, Current Time, Immediate Alert, Device Information) are removed.

## Folder layout

```
thingy53_custom_service/
├── CMakeLists.txt          ← lists the source files to compile
├── prj.conf                ← features turned on for every board
├── Kconfig.sysbuild        ← which extra firmware images to build
├── VERSION                 ← firmware version (used by the bootloader)
├── README.md
├── src/
│   ├── main.c              ← startup, LEDs, button, advertising, connections
│   ├── my_service.h        ← your UUIDs + one helper function
│   └── my_service.c        ← the custom service and its 2 characteristics
├── boards/
│   ├── thingy53_nrf5340_cpuapp.conf      ← extra settings only for Thingy:53
│   └── thingy53_nrf5340_cpuapp_ns.conf   ← same, for the "non-secure" variant
└── sysbuild/
    ├── mcuboot/            ← settings for the bootloader image
    │   ├── prj.conf
    │   ├── app.overlay
    │   └── boards/thingy53_nrf5340_cpuapp.conf   ← enables USB recovery
    └── ipc_radio/prj.conf  ← settings for the network-core (radio) image
```

The files fall into two groups: the ones you edit to change behaviour, and the ones that set up the board.

## 1. The files you edit (`src/` and `prj.conf`)

### `src/my_service.h`

Holds the service's identity:

- **Three 128-bit UUIDs:** one for the service and one for each characteristic. They differ only in the first block (`a000`, `a001`, `a002`), which makes them easy to read in the phone app. Generate your own (for example with `uuidgen`) for a real product.
- **`my_service_set_button()`:** a function `main.c` calls whenever the button changes.

### `src/my_service.c`

Defines the service itself:

- **Two read callbacks:** `read_message()` and `read_button()`. Each runs when the phone reads that characteristic, and returns the value with `bt_gatt_attr_read()`.
- **`BT_GATT_SERVICE_DEFINE(...)`:** builds the GATT table at compile time, so there is no init function to call. The table contains:
  - `BT_GATT_PRIMARY_SERVICE`: the service.
  - `BT_GATT_CHARACTERISTIC`: one per characteristic, each with `BT_GATT_CHRC_READ` (the phone may only read) and `BT_GATT_PERM_READ` (no pairing needed).
  - `BT_GATT_CUD("Message")` / `BT_GATT_CUD("Button")`: optional labels, so the app shows names instead of raw UUIDs.

### `src/main.c`

Runs the device, using the same structure as the LBS sample:

1. Starts the LEDs and the button (DK library, which also supports Thingy:53).
2. Calls `bt_enable()` to start Bluetooth.
3. Starts advertising. The advertising packet carries the name `Kosen_Demo`; the scan response carries the service UUID.
4. Turns LED2 on while connected and back off when disconnected. After a disconnect, the `recycled` callback restarts advertising.
5. On every button change, calls `my_service_set_button()`.
6. Blinks LED1 every second in the main loop to show it is alive.

### `prj.conf`

Turns on Bluetooth as a peripheral, sets the device name, and enables the DK library. The standard services are simply left out:
the Zephyr sample's `CONFIG_BT_HRS`, `BT_BAS`, `BT_CTS`, `BT_IAS` and `BT_DIS`, and LBS's `CONFIG_BT_LBS`.

## 2. The board setup files (from LBS, mostly unchanged)

The Thingy:53 has an nRF5340 chip with **two cores**. These files are what made the LBS sample work on it.

### `Kconfig.sysbuild`

Tells the build to produce several firmware images at once:

- **Your app** on the application core.
- **`ipc_radio`** on the network core, which runs the Bluetooth radio controller. Your app talks to it over IPC.
- **MCUboot**, the bootloader, together with Partition Manager to split up the flash.

### `boards/thingy53_nrf5340_cpuapp*.conf`

Applied automatically when you build for Thingy:53. Switches on logging, asserts and a bigger work-queue stack.

Bluetooth DFU (the SMP service) is turned off here with `CONFIG_NCS_SAMPLE_MCUMGR_BT_OTA_DFU=n`, so the phone shows only
your custom service. Set it to `y` if you want to update the board from the nRF Connect Device Manager app again.

### `sysbuild/mcuboot/`

Configures the bootloader. Its Thingy:53 file enables **USB serial recovery**: holding the button at power-on lets
nRF Connect Programmer flash the board without a debug probe.

It also sets `CONFIG_BOOT_MAX_IMG_SECTORS=256`. This is missing from the `peripheral_lbs` sample in NCS v3.3.5.
Thingy:53's app slot is 224 flash pages of 4 KB, but without this setting MCUboot only allows 128. MCUboot then
rejects the app ("Unable to find bootable image") and the board looks dead: no LED, no Bluetooth, no USB.

### `sysbuild/ipc_radio/prj.conf`

Configures the radio firmware on the network core.

## GATT table

| Item | UUID | Value |
|---|---|---|
| Service | `0000a000-1212-efde-1523-785feabcd123` | |
| Message (read) | `0000a001-1212-efde-1523-785feabcd123` | `"Hello from Thingy:53"` (UTF-8) |
| Button (read) | `0000a002-1212-efde-1523-785feabcd123` | `0x00` released, `0x01` pressed |

The phone also shows Generic Access and Generic Attribute, which every Bluetooth LE device has.

## How a read works end to end

```
Phone (nRF Connect)                 Thingy:53
───────────────────                 ─────────
scan  ──────────────────────────►   advertising "Kosen_Demo" + service UUID
connect ────────────────────────►   connected() → LED2 on
discover services ──────────────►   returns GATT table from BT_GATT_SERVICE_DEFINE
read "Button" ──────────────────►   read_button() → returns button_state (0/1)
                                    ▲
                (you press button)  button_changed() → my_service_set_button(1)
```

## Build

Run from this folder in an nRF Connect SDK v3.3.5 terminal:

```bash
west build -b thingy53/nrf5340/cpuapp --sysbuild -p always
```

The build puts these in `build/`:

- **`dfu_application.zip`:** app and radio firmware, signed for MCUboot. Load this with nRF Connect Programmer over USB.
- **`merged.hex` / `merged_CPUNET.hex`:** full images for flashing with a debug probe.

## Flash

- **USB:** hold the Thingy's button while switching it on to enter MCUboot serial recovery, then load
  `build/dfu_application.zip` in nRF Connect Programmer.
- **Debug probe:** `west flash`.

## Adding another "get" characteristic

1. Add a UUID in `my_service.h`, for example `0x0000a003, ...`.
2. Write a `read_xxx()` callback in `my_service.c` that returns the value with `bt_gatt_attr_read()`.
3. Add one more `BT_GATT_CHARACTERISTIC(...)` line, plus an optional `BT_GATT_CUD`, inside `BT_GATT_SERVICE_DEFINE`.

You don't need to change `main.c` or the config files.
