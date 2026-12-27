# ESP Gameboy

It is as the title says. It's a recreation of the Game Boy, built around ESP32-S3 using [ESP-IDF](https://docs.espressif.com/projects/esp-idf/en/stable/esp32/get-started/linux-macos-setup-legacy.html).

Here are some of the external libraries I used:

- [Peanut-GB](https://github.com/deltabeard/peanut-gb)
- [minigb_apu](https://github.com/deltabeard/minigb_apu)

[Espressif](https://www.espressif.com/) don't deserve any credit.

(P.S. Thank you to whoever wrote [this](https://www.transkommunikation.ch/dateien/schaltungen/space_station_receiver/informationen/08_-_reducing_hiss_in_an_lm386_audio_amplifier.pdf)
I really appreciate having my time wasted on an audio goose chase)

## Hardware
- [ESP32-S3 N16R8](https://www.amazon.co.uk/ESP32-DevKitC-WROOM1-Development-Bluetooth/dp/B0CLD4QKT1)
- [LCD screen](https://www.amazon.co.uk/ILI9341-Screen-Display-Arduino-Raspberry/dp/B07YTWRZGR)
- [Shift reg (74HC165)](https://www.amazon.co.uk/VGOL-Serial-Out-SN74HC165N-Communication-Instruments/dp/B0D314YPZK)
- [SD card reader](https://www.amazon.co.uk/dp/B09YYG6BT3) (ngl, this one is kinda finicky, you have to take your SD card out and put it back in again sometimes but most of the time it works without any problem)
- [Audio amplifier (I2S/DAC)](https://www.amazon.co.uk/dp/B0C9HG6N8X)
- some resistors, capacitors, and buttons (obviously)
- hardware for power will be added later

## Pictures
<img width="3024" height="4032" alt="IMG-20261227-WA0001" src="https://github.com/user-attachments/assets/add0f668-4d96-4b21-804e-a5f78f0761c0" />
<img width="3024" height="4032" alt="IMG-20261227-WA0003" src="https://github.com/user-attachments/assets/11fe1b71-d2a0-4437-8ed1-c92d72a3fc66" />

