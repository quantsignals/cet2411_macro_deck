#include <string.h>

#include "pico/unique_id.h"
#include "tusb.h"

// The Pico exposes a keyboard and a serial port on the same USB cable.
// The vendor and product IDs are for development use.
enum {
    STRING_LANGUAGE = 0,
    STRING_MANUFACTURER = 1,
    STRING_PRODUCT = 2,
    STRING_SERIAL = 3
};

static const tusb_desc_device_t device = {
    .bLength = sizeof(tusb_desc_device_t),
    .bDescriptorType = TUSB_DESC_DEVICE,
    .bcdUSB = 0x0200,
    .bDeviceClass = TUSB_CLASS_MISC,
    .bDeviceSubClass = MISC_SUBCLASS_COMMON,
    .bDeviceProtocol = MISC_PROTOCOL_IAD,
    .bMaxPacketSize0 = CFG_TUD_ENDPOINT0_SIZE,
    .idVendor = 0xCAFE,
    .idProduct = 0x4010,
    .bcdDevice = 0x0100,
    .iManufacturer = STRING_MANUFACTURER,
    .iProduct = STRING_PRODUCT,
    .iSerialNumber = STRING_SERIAL,
    .bNumConfigurations = 1
};

uint8_t const* tud_descriptor_device_cb(void) {
    return (uint8_t const*)&device;
}

static uint8_t const keyboard_report[] = {TUD_HID_REPORT_DESC_KEYBOARD()};

uint8_t const* tud_hid_descriptor_report_cb(uint8_t instance) {
    (void)instance;
    return keyboard_report;
}

enum {
    INTERFACE_KEYBOARD = 0,
    INTERFACE_SERIAL_CONTROL,
    INTERFACE_SERIAL_DATA,
    INTERFACE_COUNT
};

#define CONFIG_LEN (TUD_CONFIG_DESC_LEN + TUD_HID_DESC_LEN + TUD_CDC_DESC_LEN)

static uint8_t const configuration[] = {
    TUD_CONFIG_DESCRIPTOR(1, INTERFACE_COUNT, 0, CONFIG_LEN, 0, 100),
    TUD_HID_DESCRIPTOR(INTERFACE_KEYBOARD, 0, HID_ITF_PROTOCOL_KEYBOARD,
                       sizeof(keyboard_report), 0x81, 16, 5),
    // Serial uses two interfaces and three endpoints: notification, OUT, IN.
    TUD_CDC_DESCRIPTOR(INTERFACE_SERIAL_CONTROL, 0, 0x82, 8, 0x03, 0x83, 64)
};

uint8_t const* tud_descriptor_configuration_cb(uint8_t index) {
    (void)index;
    return configuration;
}

uint16_t const* tud_descriptor_string_cb(uint8_t index, uint16_t langid) {
    (void)langid;

    static uint16_t descriptor[32];
    char serial[2 * PICO_UNIQUE_BOARD_ID_SIZE_BYTES + 1];
    const char* text;

    switch (index) {
        case STRING_LANGUAGE:
            descriptor[0] = (TUSB_DESC_STRING << 8) | 4;
            descriptor[1] = 0x0409; // English (United States).
            return descriptor;
        case STRING_MANUFACTURER:
            text = "CET 2411";
            break;
        case STRING_PRODUCT:
            text = "CityTech Macro Deck";
            break;
        case STRING_SERIAL:
            pico_get_unique_board_id_string(serial, sizeof serial);
            text = serial;
            break;
        default:
            return NULL;
    }

    // All strings here are ASCII. Widen each character to UTF-16 for USB.
    size_t length = strlen(text);
    if (length > 31) {
        length = 31;
    }
    for (size_t i = 0; i < length; ++i) {
        descriptor[i + 1] = (uint8_t)text[i];
    }

    // The first word holds the byte length and descriptor type.
    descriptor[0] = (TUSB_DESC_STRING << 8) | (2 * length + 2);
    return descriptor;
}

uint16_t tud_hid_get_report_cb(uint8_t instance, uint8_t id,
                               hid_report_type_t type, uint8_t* buffer,
                               uint16_t length) {
    (void)instance;
    (void)id;
    (void)type;
    (void)buffer;
    (void)length;
    return 0;
}

void tud_hid_set_report_cb(uint8_t instance, uint8_t id,
                           hid_report_type_t type, uint8_t const* buffer,
                           uint16_t length) {
    // The macro deck has no keyboard indicator lights to update.
    (void)instance;
    (void)id;
    (void)type;
    (void)buffer;
    (void)length;
}
