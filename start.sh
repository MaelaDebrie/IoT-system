#!/bin/bash
mosquitto -c mosquitto.conf &
python3 ./client_mqtt_pi.py &
flask run