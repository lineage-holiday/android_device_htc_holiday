/*
 * Copyright (C) 2011 The CyanogenMod Project
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *      http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

// Holiday exposes two indicator channels, green and amber.
#include <errno.h>
#include <fcntl.h>
#include <hardware/lights.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
static struct light_state_t battery, notification;

static int set_value(const char *node, int value)
{
    char buf[16];
    int len = snprintf(buf, sizeof(buf), "%d\n", value);
    int fd = open(node, O_WRONLY | O_CLOEXEC);
    if (fd < 0)
        return -errno;
    ssize_t n = write(fd, buf, len);
    int result = n == len ? 0 : (n < 0 ? -errno : -EIO);
    close(fd);
    return result;
}

static int display(struct light_device_t *dev, const struct light_state_t *s)
{
    (void)dev;
    unsigned c = s->color;
    int level = (77 * ((c >> 16) & 255) + 150 * ((c >> 8) & 255)
                 + 29 * (c & 255)) >> 8;
    return set_value("/sys/class/leds/lcd-backlight/brightness", level);
}

static int buttons(struct light_device_t *dev, const struct light_state_t *s)
{
    (void)dev;
    return set_value("/sys/class/leds/button-backlight/brightness",
                     (s->color & 0xffffff) ? 255 : 0);
}

static int indicator(struct light_state_t *slot, const struct light_state_t *s)
{
    pthread_mutex_lock(&lock);
    *slot = *s;
    const struct light_state_t *active =
        (notification.color & 0xffffff) ? &notification : &battery;
    int amber = !!(active->color & 0xff0000);
    int green = !amber && (active->color & 0xffff);
    int blink = active->flashMode != LIGHT_FLASH_NONE;
    int rc = set_value("/sys/class/leds/amber/brightness", amber);
    int second = set_value("/sys/class/leds/green/brightness", green);
    if (amber)
        set_value("/sys/class/leds/amber/blink", blink ? 4 : 0);
    if (green)
        set_value("/sys/class/leds/green/blink", blink ? 1 : 0);
    pthread_mutex_unlock(&lock);
    return rc ? rc : second;
}

static int charging(struct light_device_t *dev, const struct light_state_t *s)
{
    (void)dev;
    return indicator(&battery, s);
}

static int notify_light(struct light_device_t *dev, const struct light_state_t *s)
{
    (void)dev;
    return indicator(&notification, s);
}

static int close_light(struct hw_device_t *dev)
{
    free(dev);
    return 0;
}

static int open_light(const struct hw_module_t *module, const char *name,
                      struct hw_device_t **out)
{
    struct light_device_t *dev = calloc(1, sizeof(*dev));
    if (!dev)
        return -ENOMEM;
    if (!strcmp(name, LIGHT_ID_BACKLIGHT))
        dev->set_light = display;
    else if (!strcmp(name, LIGHT_ID_BUTTONS))
        dev->set_light = buttons;
    else if (!strcmp(name, LIGHT_ID_BATTERY))
        dev->set_light = charging;
    else if (!strcmp(name, LIGHT_ID_NOTIFICATIONS))
        dev->set_light = notify_light;
    else {
        free(dev);
        return -EINVAL;
    }
    dev->common.tag = HARDWARE_DEVICE_TAG;
    dev->common.module = (struct hw_module_t *)module;
    dev->common.close = close_light;
    *out = &dev->common;
    return 0;
}

static struct hw_module_methods_t methods = { .open = open_light };
struct hw_module_t HAL_MODULE_INFO_SYM = {
    .tag = HARDWARE_MODULE_TAG,
    .module_api_version = HARDWARE_MODULE_API_VERSION(1, 0),
    .hal_api_version = HARDWARE_HAL_API_VERSION,
    .id = LIGHTS_HARDWARE_MODULE_ID,
    .name = "HTC Holiday lights",
    .author = "LineageOS contributors",
    .methods = &methods,
};
