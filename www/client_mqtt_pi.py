# server side mqtt client that receives data readings and updates/maintains database

import paho.mqtt.client as mqtt
import json
from datetime import datetime

def on_connect(client, userdata, flags, rc): # Callback connexion broker
    print("Connecté " + str(rc))
    # mqtt client
    client.subscribe("photo_pir") # subscribe to ESP32 with pir (Grace's)
    client.subscribe() # subscribe to ESP32 with buzzer (Maela's)
    # clear database 
    open('./database/db.json', 'w').close()
    with open('./database/db.json', 'w') as f:
        json.dump([], f)

def on_message(client, userdata, msg): # Callback subscriber

    # get time
    dt = datetime.now()
    timeStamp = ('%Y-%m-%d %H:%M:%S') # convert to common date string format
    print(timeStamp)

    # get previous data so as to not overwrite
    with open('./database/db.json') as f:
        data = json.load(f) 

    # check which ESP32 we are receiving from 
    if (msg.topic == "photo_pir"): 
        if ((len(data)) == 0):
            buz = "0"
        else:
            buz = data[-1]['Buzlightlevel'] # the other ESP32 we copy over its most recent reading
        pir = str(msg.payload.decode('utf-8'))
    else:
        if ((len(data)) == 0):
            pir = "0"
        else:
            pir = data[-1]['PIRlightlevel']
        buz = str(msg.payload.decode('utf-8'))

    # check length of json file, want to limit to last 100 readings
    MAX_READINGS = 100
    if ((len(data)) == MAX_READINGS):
        del data[0] # remove first reading
    
    data.append({"time": timeStamp, "PIRlightlevel": pir, "Buzlightlevel": buz}) # add to data and rewrite json
    with open('./database/db.json', 'w') as f:
        json.dump(data, f)
    
    print("Message reçu : " + msg.topic + " " + str(msg.payload.decode('utf-8')))

client = mqtt.Client() # Création d'une instance client
client.on_connect = on_connect # Assignation des callbacks
client.on_message = on_message
client.connect("localhost", 1883, 60) # Connexion au broker
client.loop_forever() # pour attendre les messages
