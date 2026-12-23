// Host stub of the libgpiod v1 API used by lib-linux/src/gpio.cpp (Raspberry Pi GPIO, hardware only).
// Debian ships libgpiod 2, which dropped these functions; every call reports "no GPIO chip".
#pragma once
struct gpiod_chip;
struct gpiod_line;
static inline struct gpiod_chip* gpiod_chip_open_by_name(const char*) { return nullptr; }
static inline struct gpiod_line* gpiod_chip_get_line(struct gpiod_chip*, unsigned int) { return nullptr; }
static inline int gpiod_line_request_input(struct gpiod_line*, const char*) { return -1; }
static inline int gpiod_line_request_output(struct gpiod_line*, const char*, int) { return -1; }
static inline int gpiod_line_set_value(struct gpiod_line*, int) { return -1; }
static inline int gpiod_line_get_value(struct gpiod_line*) { return -1; }
