# About the Project

In this implemtation, I kept the main objective the same: read temperature, humidity, and pressure values from a sensor and transmit them to AWS IoT Core. However, I used a different code framework, including a new operating system, driver, and communication protocol. I learned a lot more about seperating functions into tasks, reading from registers, and handling global data through pointers.
The project's materials are a breadboard, ESP32 WiFi microcontroller, jumper wires, and a BME280 module.

## Breadboard and Wire Management

Here is how to wire the ESP32 and BME280 sensor:

- VCC: 3.3V
- GND to GND
- Serial Clock: GPIO 18 (green wire)
- Serial Data Input - GPIO 23 (blue wire)
- Chip Select - GPIO 5 (red wire)
- Serial Data Output - GPIO 19 (purple wire)
- 100 nF capacitor in series with VCC and GND

### Picture

![App Screenshot](breadboard.jpg)

## The Result

Using AWS IoT Core, I was able to connect my ESP32 device to the AWS service through WiFi connectivity and MQTT protocol. I created secure policies and downloaded the certificates to establish a secure connection.
I then relayed JSON formatted messages to AWS IoT Core with the BME280's readings of temperature, pressure, and humidity. This data can be monitored anywhere in the world as long as the ESP32 is connected to a power source.

## What I Learned

I learned how to use FreeRTOS with ESP-IDF to configure SPI and register read/write at a lower level. I also understood OS basics of task priority scheduling, event group driven outcomes, and queues for synchronization.
