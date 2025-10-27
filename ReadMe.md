# Interactive captors 
DEBRIE Maela & WILCOX Grace
Supervised by WAJSBURT Franck (Associate professor at LIP6, UPMC, Sorbonne Université)
April - June 2025

## References
You can find our progression log in the `ioc25-projet-debrie-wilcox.pdf` file (in French).

## Compilation and execution
- Change the ESP32 code to put your WiFi information (this is the WiFi network the ESP32 will use to communicate)
- Change the ESP32 code to specify the IP address of the MQTT broker (the element that will run the main Mosquitto server, explained below) in the `MQTT_BROKER_ADDRESS` variable
- Program your ESP32 with the code and run them
- Launch the MQTT broker with `mosquitto -c mosquitto.conf` (this file is at the root of the repository)
- Launch the database with `python3 ./client_mqtt_pi.py`
- Launch the web server with `flask run`

## Objectives
The goal of this project is to create a system in which we can get data from our ESP32 sensors (light) and send commands to them (OLED display, LED turn on/off, sound). ESP32 can also interact directy with buttons. Below is the graph of our architecture.
![architecture](archi_dessin.png)

All these components interact using the MQTT protocol. All data and commands go through a Raspberry Pi server programmed in Python.

## Files included
- The code for the ESP32s is located in the two folders `esp32_buzzer` and `esp32_pir`
- The code for the Raspi32 is located in the `www` folder
- `client_mqtt_pi.py`: the mqtt client for retrieving the values sent by the ESP32
- `app.py`: the web server (Flask)
- `templates`
- `index.html`: the web page
    - `static`: source scripts referenced by the HTML page
- `charts.js`: generates the graph
- `gcharts.js`: reference for Google Charts (still requires internet access)
- `script.js`: the mqtt client for publishing commands to the ESP32
        - `mqtt.js`: reference for mqtt
- `cute.css`: styling of the HTML page
- `database` -> `db.json`: the database for light level measurements
- `data`-> `pir.json`: the database for pir measurements (not used in the end)
    - `mosquitto.conf`: the configuration file for the MQTT broker
- `start.sh`: script that launches everything (Wi-Fi access point, MQTT broker, web server, Python MQTT client) 