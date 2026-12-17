#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <hidapi.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define ASUS_VENDOR_ID 0x0b05
#define UX8406CA_USB_KEYBOARD_ID 0x1bf2
#define UX8406CA_BLUETOOTH_KEYBOARD_ID 0x1bf3
#define CONTROL_INTERFACE 4
#define VENDOR_USAGE_PAGE 0xff31
#define VENDOR_USAGE 0x0076

static int is_control_collection(const struct hid_device_info *device) {
    if (device->vendor_id != ASUS_VENDOR_ID)
        return 0;
    if (device->product_id == UX8406CA_USB_KEYBOARD_ID)
        return device->interface_number == CONTROL_INTERFACE;
    if (device->product_id == UX8406CA_BLUETOOTH_KEYBOARD_ID)
        return device->usage_page == VENDOR_USAGE_PAGE &&
               device->usage == VENDOR_USAGE;
    return 0;
}

static void usage(const char *program) {
    fprintf(stderr,
            "Usage: %s media|function|listen|backlight <0|1|2|3>|mic-led <0|1>\n",
            program);
}

int main(int argc, char **argv) {
    unsigned char report[16] = {
        0x5a, 0xd0, 0x4e, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    };
    struct hid_device_info *devices = NULL;
    struct hid_device_info *item = NULL;
    hid_device *keyboard = NULL;
    const char *command;
    int result = 1;

    if (argc < 2 || argc > 3) {
        usage(argv[0]);
        return 2;
    }

    command = argv[1];
    if (strcmp(command, "media") == 0 && argc == 2) {
        report[3] = 0x00;
    } else if (strcmp(command, "function") == 0 && argc == 2) {
        report[3] = 0x01;
    } else if (strcmp(command, "listen") == 0 && argc == 2) {
        /* No output report is sent in listener mode. */
    } else if (strcmp(command, "backlight") == 0 && argc == 3 &&
               strlen(argv[2]) == 1 && argv[2][0] >= '0' && argv[2][0] <= '3') {
        report[1] = 0xba;
        report[2] = 0xc5;
        report[3] = 0xc4;
        report[4] = (unsigned char)(argv[2][0] - '0');
    } else if (strcmp(command, "mic-led") == 0 && argc == 3 &&
               strlen(argv[2]) == 1 && (argv[2][0] == '0' || argv[2][0] == '1')) {
        report[1] = 0xd0;
        report[2] = 0x7c;
        report[3] = (unsigned char)(argv[2][0] - '0');
    } else {
        usage(argv[0]);
        return 2;
    }

    if (hid_init() != 0) {
        fprintf(stderr, "ux8406ca-fn-send: hidapi initialization failed\n");
        return 1;
    }

    devices = hid_enumerate(ASUS_VENDOR_ID, 0x0000);
    for (item = devices; item != NULL; item = item->next) {
        if (!is_control_collection(item))
            continue;
        keyboard = hid_open_path(item->path);
        if (keyboard == NULL) {
            fprintf(stderr,
                    "ux8406ca-fn-send: cannot open the UX8406CA keyboard's "
                    "vendor HID collection; "
                    "check the udev rule and reconnect the keyboard\n");
            result = 1;
            goto out;
        }
        break;
    }

    if (keyboard == NULL) {
        fprintf(stderr,
                "ux8406ca-fn-send: UX8406CA keyboard control collection not found\n");
        result = 3;
        goto out;
    }

    if (strcmp(command, "listen") == 0) {
        unsigned char input[64];
        unsigned char active_command = 0x00;
        long long last_emit_ms[256] = {0};
        int length;

        while ((length = hid_read(keyboard, input, sizeof(input))) >= 0) {
            if (length < 2 || input[0] != 0x5a)
                continue;
            if (input[1] == 0x00) {
                /* F4 acts on release, as on Windows: each tap cycles once and
                 * a held key cycles once when it is let go. Measured over USB:
                 * one 5a c7 press and one 5a 00 release, even when held. */
                if (active_command == 0xc7) {
                    puts("backlight");
                    fflush(stdout);
                }
                active_command = 0x00;
                continue;
            }
            if (input[1] == active_command)
                continue;
            /* Any other vendor key pressed while F4 is held cancels F4. */
            active_command = input[1];
            if (active_command == 0xc7)
                continue;
            if (active_command != 0x10 && active_command != 0x20) {
                struct timespec now;
                long long now_ms;

                clock_gettime(CLOCK_MONOTONIC, &now);
                now_ms = (long long)now.tv_sec * 1000 + now.tv_nsec / 1000000;
                if (now_ms - last_emit_ms[active_command] < 2000)
                    continue;
                last_emit_ms[active_command] = now_ms;
            }
            if (active_command == 0x4e)
                puts("toggle");
            else if (active_command == 0x10)
                puts("brightness-down");
            else if (active_command == 0x20)
                puts("brightness-up");
            else if (active_command == 0x7c)
                puts("microphone-mute");
            else if (active_command == 0x7e)
                puts("emoji");
            else
                continue;
            fflush(stdout);
        }
        fwprintf(stderr, L"ux8406ca-fn-send: HID listener ended: %ls\n",
                 hid_error(keyboard));
        result = 4;
        goto out;
    }

    if (hid_send_feature_report(keyboard, report, sizeof(report)) < 0) {
        fwprintf(stderr, L"ux8406ca-fn-send: feature report failed: %ls\n",
                 hid_error(keyboard));
        result = 1;
        goto out;
    }

    if (strcmp(command, "backlight") == 0)
        printf("ux8406ca-fn-send: applied keyboard backlight level %s\n", argv[2]);
    else if (strcmp(command, "mic-led") == 0)
        printf("ux8406ca-fn-send: applied microphone LED state %s\n", argv[2]);
    else
        printf("ux8406ca-fn-send: applied %s-default mode\n", command);
    result = 0;

out:
    if (keyboard != NULL)
        hid_close(keyboard);
    hid_free_enumeration(devices);
    hid_exit();
    return result;
}
