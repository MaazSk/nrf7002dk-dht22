# nrf7002dk-dht22

A Zephyr RTOS application for the Nordic **nRF7002DK** that reads
temperature and humidity from a **DHT22** (AM2302) sensor over a single
GPIO pin, using a hand-rolled bit-banged driver, and logs the readings
every 5 seconds.

## How it works

The DHT22 uses a single-wire, timing-based protocol rather than a
standard bus like I2C or SPI, so this project talks to it directly
through GPIO instead of the Zephyr sensor subsystem. [src/main.c](src/main.c)
implements the protocol by hand:

1. `dht22_start_signal()` drives the data line low for 20 ms to wake the
   sensor, then releases it and switches the pin to input so the sensor
   can respond.
2. `dht22_read_bit()` / `dht22_wait_for()` poll the line and time the
   high/low pulses to decode each of the 40 data bits.
3. `dht22_read()` collects 5 bytes (16-bit humidity, 16-bit temperature,
   8-bit checksum), verifies the checksum, and returns the raw bytes.
4. `main()` loops forever, reading the sensor every 5 seconds, converting
   the raw values to floats (`temperature`, `humidity`), and logging them
   with `LOG_INF`. Read failures (timeout or bad checksum) are logged
   with `LOG_ERR`.

## Hardware setup

| DHT22 pin | Connects to |
|-----------|-------------|
| VCC       | 3.3V        |
| GND       | GND         |
| DATA      | GPIO1.11 on the nRF7002DK (see below) |

A pull-up resistor (typically 4.7 kΩ–10 kΩ) between DATA and VCC is
required unless your DHT22 breakout board already includes one.

The data pin is declared in the devicetree overlay
[boards/nrf7002dk_nrf5340_cpuapp_ns.overlay](boards/nrf7002dk_nrf5340_cpuapp_ns.overlay):

```dts
dht22: dht {
    compatible = "aosong,dht";
    status = "okay";
    dio-gpios = <&gpio1 11 0>;
};
```

To use a different pin, change the `dio-gpios` property to the port/pin
you wired the sensor to.

## Building and flashing

This is a standard Zephyr/nRF Connect SDK application. From a west
workspace with the nRF Connect SDK installed:

```bash
west build -b nrf7002dk/nrf5340/cpuapp/ns
west flash
```

View sensor readings over the board's serial port (e.g. with a terminal
at 115200 baud, or `west espressif monitor` / `minicom` / `screen`
depending on your setup).

## Configuration

Key options in [prj.conf](prj.conf):

- `CONFIG_LOG=y` — enables logging so readings are printed via `LOG_INF`.
- `CONFIG_SENSOR=y`, `CONFIG_DHT=y` — enable Zephyr's sensor subsystem and
  DHT driver support (not currently used by the bit-banged read path in
  `main.c`, but required for the devicetree node to bind).
- `CONFIG_CBPRINTF_FP_SUPPORT=y` — enables floating-point format
  specifiers (`%.1f`) in log output, needed to print temperature and
  humidity values.

## Example output

```
[00:00:00.123,000] <inf> main: NRF7002DK and DHT22 sensor interfacing
[00:00:05.456,000] <inf> main: Temp: 23.4 C  Humidity: 45.2 %
[00:00:10.789,000] <inf> main: Temp: 23.5 C  Humidity: 45.0 %
```

## License

MIT — see [LICENSE](LICENSE).
