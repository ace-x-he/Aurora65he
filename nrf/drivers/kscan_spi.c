/*im gonna put a detail explanation here
*/

#define DT_DRV_COMPAT aurora_kscan_spi

#include <string.h>
#include <zephyr/device.h>
#include <zephyr/kernel.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/drivers/kscan.h>
#include <zephyr/drivers/spi.h>
#include <zephyr/sys/byteorder.h>
#include <zephyr/sys/crc.h>

#define NUM_KEYS 68
#define MAP_LEN 9
#define PKT_LEN 11

static const struct device *const bus = DEVICE_DT_GET(DT_INST_BUS(0));
static const struct spi_config cfg = {
    .operation = SPI_OP_MODE_SLAVE | SPI_WORD_SET(8) | SPI_TRANSFER_MSB,
    .slave = DT_INST_REG_ADDR(0)
};

static kscan_callback_t callback;
static bool enabled;
static uint8_t state[MAP_LEN];
static const struct gpio_dt_spec ready = GPIO_DT_SPEC_INST_GET(0, ready_gpios);
static struct k_poll_signal done;
static uint8_t rx[PKT_LEN];
static const struct device *self;

K_THREAD_STACK_DEFINE(stack, 1024);
static struct k_thread thread;

static bool valid(const uint8_t *packet) {
    uint16_t expected = sys_get_le16(&packet[MAP_LEN]);
    uint16_t actual = crc16_itu_t(0xffff, packet, MAP_LEN);
    return expected == actual;
}

static void apply(const uint8_t *map) {
    for (int k = 0; k < NUM_KEYS; k++) {
        bool now = map[k / 8] & BIT(k % 8);
        bool was = state[k / 8] & BIT(k % 8);
        if (now != was && enabled && callback) {
            callback(self, 0, k, now);
        }
    }
    memcpy(state, map, MAP_LEN);
}

static void rx_thread(void *a, void *b, void *c) {
    static const uint8_t released[MAP_LEN];
    const struct spi_buf buf = {.buf = rx, .len = PKT_LEN};
    const struct spi_buf_set set = {.buffers = &buf, .count = 1};
    struct k_poll_event event = K_POLL_EVENT_INITIALIZER(K_POLL_TYPE_SIGNAL, K_POLL_MODE_NOTIFY_ONLY, &done);

    while (true) {
        unsigned int signaled;
        int result;
        memset(rx, 0, PKT_LEN);
        k_poll_signal_reset(&done);
        event.state = K_POLL_STATE_NOT_READY;

        if (spi_read_signal(bus, &cfg, &set, &done) < 0) {
            k_msleep(10);
            continue;
        }
        gpio_pin_set_dt(&ready, 1);
        /*no stick if the h7 dont respond for 500ms*/
        while (k_poll(&event, 1, K_MSEC(500)) == -EAGAIN) {
            apply(released);
        }
        gpio_pin_set_dt(&ready, 0);
        k_poll_signal_check(&done, &signaled, &result);
        if (signaled && result >= 0 && valid(rx)) {
            apply(rx);
        }
    }
}

static int spi_kscan_config(const struct device *dev, kscan_callback_t cb) {
    callback = cb;
    return 0;
}

static int spi_kscan_enable(const struct device *dev) {
    enabled = true;
    return 0;
}

static int spi_kscan_disable(const struct device *dev) {
    enabled = false;
    return 0;
}

static int spi_kscan_init(const struct device *dev) {
    if (!device_is_ready(bus) || !gpio_is_ready_dt(&ready)) {
        return -ENODEV;
    }
    int ret = gpio_pin_configure_dt(&ready, GPIO_OUTPUT_INACTIVE);
    if (ret < 0) return ret;
    k_poll_signal_init(&done);
    self = dev;
    k_thread_create(&thread, stack, K_THREAD_STACK_SIZEOF(stack), rx_thread, NULL, NULL, NULL, K_PRIO_COOP(7), 0, K_NO_WAIT);
    return 0;
}

static const struct kscan_driver_api api = {
    .config = spi_kscan_config,
    .enable_callback = spi_kscan_enable,
    .disable_callback = spi_kscan_disable,
};

DEVICE_DT_INST_DEFINE(0, spi_kscan_init, NULL, NULL, NULL, POST_KERNEL, CONFIG_KERNEL_INIT_PRIORITY_DEFAULT, &api);