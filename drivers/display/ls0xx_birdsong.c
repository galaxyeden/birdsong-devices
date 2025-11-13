/*
 * Copyright (c) 2020 Rohit Gujarathi
 * Copyright (c) 2025 eden ariel
 * SPDX-FileCopyrightText: Copyright The Zephyr Project Contributors
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * This is a modified version of the Sharp ls0xx driver, to add serial VCOM
 * inversion - the goal is to get these changes upstream in Zephyr via
 * zephyrproject-rtos/zephyr #96396
 *
 * This version is also compatible with Zephyr 4.1 while upstream work is
 * targeting 4.3.
 */

#define DT_DRV_COMPAT sharp_ls0xx_birdsong

#include <zephyr/logging/log.h>
LOG_MODULE_REGISTER(skji, CONFIG_DISPLAY_LOG_LEVEL);

#include <errno.h>
#include <string.h>

#include <zephyr/drivers/display.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/drivers/spi.h>
#include <zephyr/init.h>
#include <zephyr/sys/byteorder.h>

#include "display/ls0xx_birdsong.h"

#if DT_INST_PROP(0, serial_vcom_inversion) || \
    DT_INST_NODE_HAS_PROP(0, extcomin_gpios)
#define USE_VCOM_THREAD true
#endif /* DT_INST_PROP(0, serial_vcom_inversion) || DT_INST_NODE_HAS_PROP(0, \
          extcomin_gpios) */

struct ls0xx_config {
  struct spi_dt_spec bus;
#if DT_INST_NODE_HAS_PROP(0, disp_en_gpios)
  struct gpio_dt_spec disp_en_gpio;
#endif
#if DT_INST_NODE_HAS_PROP(0, extcomin_gpios)
  struct gpio_dt_spec extcomin_gpio;
#endif
  int serial_vcom_int;
};

struct ls0xx_birdsong ls0xx_birdsong = {
    .vcom_int_app = DT_INST_PROP_OR(0, serial_vcom_interval, LS0XX_MAX_VCOM_MSEC),
};
struct ls0xx_birdsong* mem_disp_birds = &ls0xx_birdsong;

int ls0xx_set_vcom_ext_powered() {
  mem_disp_birds->vcom_int_app = CONFIG_LS0XX_VCOM_INTERVAL_EXT_POWERED;
  return 0;    
};
int ls0xx_set_vcom_battery() {
  mem_disp_birds->vcom_int_app = CONFIG_LS0XX_VCOM_INTERVAL_BATTERY;
  return 0;    
};
int ls0xx_set_vcom_idle() {
  mem_disp_birds->vcom_int_app = CONFIG_LS0XX_VCOM_INTERVAL_IDLE;
  return 0;    
};
int ls0xx_set_vcom_interval(int vcom) {
  mem_disp_birds->vcom_int_app = vcom < 1 ? 1 : vcom > 1000 ? 1000 : vcom;
  return 0;    
};


/* This semaphore is used to prevent display refreshes from being
 * interrupted by commands mid-refresh
 */
K_SEM_DEFINE(ls0xx_bus_sem, 0, 1);

static int ls0xx_blanking_off(const struct device* dev) {
#if DT_INST_NODE_HAS_PROP(0, disp_en_gpios)
  const struct ls0xx_config* config = dev->config;

  return gpio_pin_set_dt(&config->disp_en_gpio, 1);
#else
  LOG_WRN("Unsupported");
  return -ENOTSUP;
#endif
}

static int ls0xx_blanking_on(const struct device* dev) {
#if DT_INST_NODE_HAS_PROP(0, disp_en_gpios)
  const struct ls0xx_config* config = dev->config;

  return gpio_pin_set_dt(&config->disp_en_gpio, 0);
#else
  LOG_WRN("Unsupported");
  return -ENOTSUP;
#endif
}

static int ls0xx_cmd(const struct device* dev, uint8_t* buf, uint8_t len) {
  int ret;

  const struct ls0xx_config* config  = dev->config;
  struct spi_buf             cmd_buf = {.buf = buf, .len = len};
  struct spi_buf_set         buf_set = {.buffers = &cmd_buf, .count = 1};

#if DT_INST_PROP(0, serial_vcom_inversion)
  struct ls0xx_data* data = dev->data;

  buf[0] |= data->vcom_state ? LS0XX_BIT_VCOM : 0;
  data->vcom_state = !data->vcom_state;
#endif /* DT_INST_PROP(0, serial_vcom_inversion) */
  ret = spi_write_dt(&config->bus, &buf_set);
  return ret;
}

#ifdef USE_VCOM_THREAD
/* Driver will handle VCOM toggling */
static void ls0xx_vcom_toggle(void* a, void* b, void* c) {
  const struct device* dev = a;

  const struct ls0xx_config* config = dev->config;

  while (1) {
#if DT_INST_NODE_HAS_PROP(0, extcomin_gpios)
    gpio_pin_toggle_dt(&config->extcomin_gpio);
    k_usleep(3);
    gpio_pin_toggle_dt(&config->extcomin_gpio);
    k_msleep(1000 / DT_INST_PROP(0, extcomin_frequency));
#elif DT_INST_PROP(0, serial_vcom_inversion)
    /* Waits up to 100ms as if the screen isn't free by this point,
     *  (1 frame at 10 fps) multiple refresh cycles were likely missed
     */
    if (k_sem_take(&ls0xx_bus_sem, K_MSEC(LS0XX_MAX_BUS_WAIT_MSEC)) == 0) {
      uint8_t empty_cmd[2] = {0, 0};
      /* Send empty command to toggle VCOM */
      ls0xx_cmd(dev, empty_cmd, sizeof(empty_cmd));
    } else {
      LOG_ERR("memory display semaphore not available - cmd");
    }
    /* Sleep before giving semaphore based on errors in testing */
    k_sleep(K_TICKS(LS0XX_BUS_RETURN_DELAY_TICKS));
    k_sem_give(&ls0xx_bus_sem);
    spi_release_dt(&config->bus);
#if IS_ENABLED(CONFIG_BIRDSONG_LS0XX_DYNAMIC_VCOM)
    k_msleep(mem_disp_birds->vcom_int_app);
#else
    k_msleep(config->serial_vcom_int);
#endif // IS_ENABLED(CONFIG_BIRDSONG_LS0XX_DYNAMIC_VCOM)
#endif /* DT_INST_NODE_HAS_PROP(0, extcomin_gpios) */
  }
}

K_THREAD_STACK_DEFINE(vcom_toggle_stack, 512);
struct k_thread vcom_toggle_thread;
#endif /* USE_VCOM_THREAD */

static int ls0xx_clear(const struct device* dev) {
  const struct ls0xx_config* config       = dev->config;
  uint8_t                    clear_cmd[2] = {LS0XX_BIT_CLEAR, 0};
  int                        err;
  if (k_sem_take(&ls0xx_bus_sem, K_MSEC(LS0XX_MAX_BUS_WAIT_MSEC)) == 0) {
    err = ls0xx_cmd(dev, clear_cmd, sizeof(clear_cmd));
  } else {
    LOG_ERR("memory display semaphore not available - data");
    err = -EBUSY;
  }
  k_sleep(K_TICKS(LS0XX_BUS_RETURN_DELAY_TICKS));
  k_sem_give(&ls0xx_bus_sem);
  spi_release_dt(&config->bus);
  return err;
}

static int ls0xx_update_display(const struct device* dev, uint16_t start_line,
                                uint16_t num_lines, const uint8_t* data) {
  const struct ls0xx_config* config       = dev->config;
  uint8_t                    write_cmd[1] = {LS0XX_BIT_WRITECMD};
  uint8_t                    ln           = start_line;
  uint8_t                    dummy        = 27;
  struct spi_buf             line_buf[3]  = {
      {
       .len = sizeof(ln),
       .buf = &ln,
       },
      {
       .len = LS0XX_BYTES_PER_LINE - 2,
       },
      {
       .len = sizeof(dummy),
       .buf = &dummy,
       },
  };
  struct spi_buf_set line_set = {
      .buffers = line_buf,
      .count   = ARRAY_SIZE(line_buf),
  };
  int err;
  LOG_DBG("Lines %d to %d", start_line, start_line + num_lines - 1);
  if (k_sem_take(&ls0xx_bus_sem, K_MSEC(LS0XX_MAX_BUS_WAIT_MSEC)) == 0) {
    err = ls0xx_cmd(dev, write_cmd, sizeof(write_cmd));

    /* Send each line to the screen including
     * the line number and dummy bits
     */
    for (; ln <= start_line + num_lines - 1; ln++) {
      line_buf[1].buf = (uint8_t*)data;
      err |= spi_write_dt(&config->bus, &line_set);
      data += LS0XX_PANEL_WIDTH / LS0XX_PIXELS_PER_BYTE;
    }

    /* Send another trailing 8 bits for the last line
     * These can be any bits, it does not matter
     * just reusing the write_cmd buffer
     */
    err |= ls0xx_cmd(dev, write_cmd, sizeof(write_cmd));
  } else {
    LOG_ERR("memory display semaphore not available - refresh data");
    err = -EBUSY;
  }
  k_sleep(K_TICKS(LS0XX_BUS_RETURN_DELAY_TICKS));
  k_sem_give(&ls0xx_bus_sem);
  spi_release_dt(&config->bus);
  return err;
}

/* Buffer width should be equal to display width */
static int ls0xx_write(const struct device* dev, const uint16_t x,
                       const uint16_t                          y,
                       const struct display_buffer_descriptor* desc,
                       const void*                             buf) {
  LOG_DBG("X: %d, Y: %d, W: %d, H: %d", x, y, desc->width, desc->height);
  if (buf == NULL) {
    LOG_WRN("Display buffer is not available");
    return -EINVAL;
  }

  if (desc->width != LS0XX_PANEL_WIDTH) {
    LOG_ERR("Width not a multiple of %d", LS0XX_PANEL_WIDTH);
    return -EINVAL;
  }

  if (desc->pitch != desc->width) {
    LOG_ERR("Unsupported mode");
    return -ENOTSUP;
  }

  if ((y + desc->height) > LS0XX_PANEL_HEIGHT) {
    LOG_ERR("Buffer out of bounds (height)");
    return -EINVAL;
  }

  if (x != 0) {
    LOG_ERR("X-coordinate has to be 0");
    return -EINVAL;
  }

  /* Adding 1 since line numbering on the display starts with 1 */
  return ls0xx_update_display(dev, y + 1, desc->height, buf);
}

static void ls0xx_get_capabilities(const struct device*         dev,
                                   struct display_capabilities* caps) {
  memset(caps, 0, sizeof(struct display_capabilities));
  caps->x_resolution            = LS0XX_PANEL_WIDTH;
  caps->y_resolution            = LS0XX_PANEL_HEIGHT;
  caps->supported_pixel_formats = PIXEL_FORMAT_MONO01;
  caps->current_pixel_format    = PIXEL_FORMAT_MONO01;
  caps->screen_info             = SCREEN_INFO_X_ALIGNMENT_WIDTH;
}

static int ls0xx_set_pixel_format(const struct device*            dev,
                                  const enum display_pixel_format pf) {
  if (pf == PIXEL_FORMAT_MONO01) {
    return 0;
  }

  LOG_ERR("not supported");
  return -ENOTSUP;
}

static int ls0xx_init(const struct device* dev) {
  const struct ls0xx_config* config = dev->config;
  struct ls0xx_data*         data   = dev->data;

  if (!spi_is_ready_dt(&config->bus)) {
    LOG_ERR("SPI bus %s not ready", config->bus.bus->name);
    return -ENODEV;
  }

#if DT_INST_NODE_HAS_PROP(0, disp_en_gpios)
  if (!gpio_is_ready_dt(&config->disp_en_gpio)) {
    LOG_ERR("DISP port device not ready");
    return -ENODEV;
  }
  LOG_INF("Configuring DISP pin to OUTPUT_HIGH");
  gpio_pin_configure_dt(&config->disp_en_gpio, GPIO_OUTPUT_HIGH);
#endif

#if DT_INST_NODE_HAS_PROP(0, extcomin_gpios)
  if (!gpio_is_ready_dt(&config->extcomin_gpio)) {
    LOG_ERR("EXTCOMIN port device not ready");
    return -ENODEV;
  }
  LOG_INF("Configuring EXTCOMIN pin");
  gpio_pin_configure_dt(&config->extcomin_gpio, GPIO_OUTPUT_LOW);
#endif /* DT_INST_NODE_HAS_PROP(0, extcomin_gpios) */
  data->vcom_state = false;
  /* Give the semaphore to allow bus access */
  k_sem_give(&ls0xx_bus_sem);
#ifdef USE_VCOM_THREAD
  /* Start thread for toggling VCOM */
  k_tid_t vcom_toggle_tid = k_thread_create(
      &vcom_toggle_thread, vcom_toggle_stack,
      K_THREAD_STACK_SIZEOF(vcom_toggle_stack), ls0xx_vcom_toggle, (void*)dev,
      NULL, NULL, LS0XX_VCOM_PRI, 0, K_NO_WAIT);
  k_thread_name_set(vcom_toggle_tid, "ls0xx_vcom");
#endif /* USE_VCOM_THREAD */

  /* Clear display else it shows random data */
  return ls0xx_clear(dev);
}

static struct ls0xx_data ls0xx_dev_data;

static const struct ls0xx_config ls0xx_config = {
    .bus = SPI_DT_SPEC_INST_GET(0,
                                SPI_OP_MODE_MASTER | SPI_WORD_SET(8) |
                                    SPI_TRANSFER_LSB | SPI_CS_ACTIVE_HIGH |
                                    SPI_HOLD_ON_CS | SPI_LOCK_ON,
                                0),
#if DT_INST_NODE_HAS_PROP(0, disp_en_gpios)
    .disp_en_gpio = GPIO_DT_SPEC_INST_GET(0, disp_en_gpios),
#endif
#if DT_INST_NODE_HAS_PROP(0, extcomin_gpios)
    .extcomin_gpio = GPIO_DT_SPEC_INST_GET(0, extcomin_gpios),
#endif
#if DT_INST_PROP(0, serial_vcom_inversion)
    .serial_vcom_int = CONFIG_LS0XX_VCOM_INTERVAL_EXT_POWERED,
#endif /* DT_INST_PROP(0, serial_vcom_inversion) */
};
static DEVICE_API(display, ls0xx_driver_api) = {
    .blanking_on      = ls0xx_blanking_on,
    .blanking_off     = ls0xx_blanking_off,
    .write            = ls0xx_write,
    .get_capabilities = ls0xx_get_capabilities,
    .set_pixel_format = ls0xx_set_pixel_format,
};

DEVICE_DT_INST_DEFINE(0, ls0xx_init, NULL, &ls0xx_dev_data, &ls0xx_config,
                      POST_KERNEL, CONFIG_DISPLAY_INIT_PRIORITY,
                      &ls0xx_driver_api);
