const client = mqtt.connect("ws://localhost:9001");

// Wait for the DOM to be fully loaded before adding the event listener
document.addEventListener('DOMContentLoaded', function() {
    console.log("ok i pull up");
    
    // add mqtt connection
    client.on("connect", () => {
        client.subscribe("test", (err) => {
            if (!err) {
                client.publish("test", "present");
            } else {
                console.log("ruh roh");
            }
        });
    });
    
    client.on("message", (topic, message) => {
        console.log(`Received message: ${message.toString()} on topic: ${topic}`);
    });

});

// functions for each esp command

// control LED on ESP w pir
function led_change_pir() {
    led_pir = document.getElementById('pir_led');
    if (led_pir.innerHTML=="Allumer") {
        client.publish("led_pir", "on");
        led_pir.innerHTML="Eteindre";
    } else {
        led_pir.innerHTML="Allumer";
        client.publish("led_pir", "off");
    }
}

// control LED on ESP w buzzer
function led_change_buzzer() {
    led_buzzer = document.getElementById('buzzer_led');
    if (led_buzzer.innerHTML=="Allumer") {
        client.publish("led_buzzer", "on");
        led_buzzer.innerHTML="Eteindre";
    } else {
        client.publish("led_buzzer", "off");
        led_buzzer.innerHTML="Allumer";
    }
}

// control buzzer sound
function buzzer_change_F1() {
    client.publish("buzzer_pir", "F1");
}
function buzzer_change_android() {
    client.publish("buzzer_pir", "ANDROID");
}
function buzzer_change_idle() {
    client.publish("buzzer_pir", "IDLE");
}

// OLED control
function send_pir() {
    text = document.getElementById('text');
    val = text.value;
    client.publish("oled_pir", val);
}
function send_buzzer() {
    text = document.getElementById('text');
    val = text.value;
    client.publish("oled_buzzer", val);
}
function send_both() {
    text = document.getElementById('text');
    val = text.value;
    client.publish("oled_pir", val);
    client.publish("oled_buzzer", val);
}