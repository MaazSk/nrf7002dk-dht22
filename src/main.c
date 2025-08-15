#include <zephyr/device.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>

float humidity = 0;
float temperature = 0;

LOG_MODULE_REGISTER(main);

#define DHT22_NODE DT_ALIAS(dht22)

#if !DT_NODE_HAS_STATUS(DHT22_NODE, okay)
#error "DHT22 node is not okay"
#endif

static const struct gpio_dt_spec dht22 =
    GPIO_DT_SPEC_GET(DHT22_NODE, dio_gpios);

void dht22_start_signal(void) {
    gpio_pin_configure_dt(&dht22, GPIO_OUTPUT);
    gpio_pin_set_dt(&dht22, 0); // Pull low
    k_msleep(20);               // Hold low for at least 18ms

    gpio_pin_set_dt(&dht22, 1); // Pull high
    k_busy_wait(30);            // 20-40 us

    gpio_pin_configure_dt(&dht22, GPIO_INPUT); // Release & switch to input
}

int dht22_wait_for(int level, uint32_t timeout_us) {
    uint32_t count = 0;
    while (gpio_pin_get_dt(&dht22) != level) {
        if (count++ > timeout_us) {
            return -1;
        }
        k_busy_wait(1);
    }
    return 0;
}

int dht22_read_bit(void) {
    if (dht22_wait_for(1, 100))
        return -1;
    k_busy_wait(40); // wait 40us
    int bit = gpio_pin_get_dt(&dht22);
    if (dht22_wait_for(0, 100))
        return -1;
    return bit;
}

int dht22_read(uint8_t data[5]) {
    dht22_start_signal();

    if (dht22_wait_for(0, 100))
        return -1; // DHT pulls low
    if (dht22_wait_for(1, 100))
        return -1; // DHT pulls high
    if (dht22_wait_for(0, 100))
        return -1; // DHT pulls low to start data

    for (int i = 0; i < 40; i++) {
        int bit = dht22_read_bit();
        if (bit < 0)
            return -1;

        data[i / 8] <<= 1;
        if (bit)
            data[i / 8] |= 1;
    }

    // Checksum
    uint8_t sum = data[0] + data[1] + data[2] + data[3];
    if (sum != data[4])
        return -2;

    return 0;
}

void read_dht22(void) {}

int main(void) {
    if (!gpio_is_ready_dt(&dht22)) {
        LOG_ERR("GPIO not ready");
        return;
    }

    LOG_INF("NRF7002DK and DHT22 sensor interfacing");

    uint8_t data[5];

    while (1) {
        int ret = dht22_read(data);
        if (ret == 0) {
            uint16_t raw_hum = (data[0] << 8) | data[1];
            uint16_t raw_temp = (data[2] << 8) | data[3];
            humidity = raw_hum * 0.1f;
            temperature = raw_temp * 0.1f;
            if (raw_temp & 0x8000) {
                temperature = -temperature;
            }

            LOG_INF("Temp: %.1f C  Humidity: %.1f %%", temperature, humidity);
        } else {
            LOG_ERR("Failed to read sensor (%d)", ret);
        }
        k_sleep(K_SECONDS(5));
    }
    return 0;
}
