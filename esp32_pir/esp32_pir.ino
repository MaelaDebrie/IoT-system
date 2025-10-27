/*
 * MQTT base code is from esp32io.com
 * Buzzer code is based on "tone" example adapted for ESP32 compatibility
 * waitFor code is from Franck Wajsbürt
 */

/********* Buzzer enum *************/
// Used in a switch to determine what song to play
enum song { IDLE,
            F1,
            ANDROID };

/*********** MAILBOXES *************/
enum { EMPTY,
       FULL };  //Mailbox state

// int mailbox for led, buzzer, etc
struct mailbox_s {
  int state;
  int val;
};

// string mailbox to display a message on OLED
struct mailbox_string_s {
  int state;
  char val[100];
};
struct mailbox_s mqtt2led = { .state = EMPTY }; // Web order received through MQTT for the LED
struct mailbox_s mqtt2buzzer = { .state = EMPTY }; // Web order received through MQTT for the buzzer
struct mailbox_string_s mqtt2oled = {.state = EMPTY}; // Web string received through MQTT for the OLED

// Import pour OLED
#include <SPI.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
Adafruit_SSD1306 display(128, 64, &Wire, 16);

/********** TIMER ***************/
int timer_index = 0;          //Variable globale incrémentée à chaque nouveau timer = garantit unicité
#define MAX_WAIT_FOR_TIMER 6
unsigned int waitFor(int timer, unsigned long period) {
  static unsigned long waitForTimer[MAX_WAIT_FOR_TIMER];  // il y a autant de timers que de tâches périodiques
  unsigned long newTime = micros() / period;              // numéro de la période modulo 2^32
  int delta = newTime - waitForTimer[timer];              // delta entre la période courante et celle enregistrée
  if (delta < 0) delta = 1 + newTime;                     // en cas de dépassement du nombre de périodes possibles sur 2^32
  if (delta) waitForTimer[timer] = newTime;               // enregistrement du nouveau numéro de période
  return delta;
}

/*********** WIFI ***************/
#include <WiFi.h>

// Wifi config
WiFiClient network;
const char WIFI_SSID[] = "Raahspberry";  // WIFI SSID
const char WIFI_PASSWORD[] = "raspberry";      // WIFI PASSWORD
char MQTT_BROKER_ADDRESS[16] = {0};// = "10.42.0.1"; filled upon connection to wi-fi

void wifi_connect() {
  // Wifi setup
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  Serial.println("ESP32 - Connecting to Wi-Fi");

  while (WiFi.status() != WL_CONNECTED) { //Wait for connection success
    delay(500);
    Serial.print(".");
  }
  sprintf(MQTT_BROKER_ADDRESS, "%s", WiFi.gatewayIP().toString()); //Gets router IP and puts it in the variable - it's also the broker IP
  //Serial.printf("IP is %s\n", MQTT_BROKER_ADDRESS); //For debug
  //Serial.println();
}

/*********** MQTT ***************/
#include <MQTTClient.h>
#define CLIENT_ID "ESP32-PIR" //Will be displayed on broker console
const int MQTT_PORT = 1883;
const char MQTT_USERNAME[] = ""; //No need here
const char MQTT_PASSWORD[] = "";

MQTTClient mqtt = MQTTClient(256); //Init client

int mqtt_connect() {
  // Connect to the MQTT broker
  mqtt.begin(MQTT_BROKER_ADDRESS, MQTT_PORT, network);

  // Create a handler for incoming messages on the topic we want
  mqtt.onMessage(messageHandler);

  Serial.print("ESP32 - Connecting to MQTT broker");

  while (!mqtt.connect(CLIENT_ID, MQTT_USERNAME, MQTT_PASSWORD)) { //Wait for connection success
    Serial.print(".");
    delay(100);
  }
  Serial.println();

  if (!mqtt.connected()) {
    Serial.println("ESP32 - MQTT broker Timeout!");
    return 0;
  }
  Serial.println("ESP32  - MQTT broker Connected!");
  return 1;
}

int mqtt_subscribe(char* topic) {
  // Subscribe to a topic, the incoming messages are processed by messageHandler() function
  if (mqtt.subscribe(topic)) {
    Serial.printf("ESP32 - Subscribed to the topic: %s\n", topic);
    return 1;
  } else {
    Serial.printf("ESP32 - Failed to subscribe to the topic: %s\n", topic);
    return 0;
  }
}

void messageHandler(String& topic, String& payload) {  //Called upon reception of message
//For debug
  Serial.println("ESP32 - received from MQTT:");
  Serial.println("- topic: " + topic);
  Serial.println("- payload:");
  Serial.println(payload);

  // Switch to fill the appropriate mailbox
  //Pas grave si perte d'information ici - on veut que la valeur la plus récente soit appliquée
  if (topic == "led_pir") {
    mqtt2led.state = FULL;
    // Au cas où un ordre se perd, on vérifie ce que l'utilisateur a demandé pour ne pas faire le contraire
    if (payload == "on") mqtt2led.val = 0;
    else if (payload == "off") mqtt2led.val = 1;
  }
  if (topic == "buzzer_pir") { 
    mqtt2buzzer.state = FULL;
    if (payload == "F1") mqtt2buzzer.val = (int)F1;
    else if (payload == "ANDROID") mqtt2buzzer.val = (int)ANDROID;
    else if (payload == "IDLE") mqtt2buzzer.val = (int)IDLE;
  }

  if (topic == "oled_pir") {
    snprintf(mqtt2oled.val, 13, "%s", payload); //Etrangement ca affiche des bêtises si on écrit plus que 13 caractères donc on limite de force ici
    mqtt2oled.state = FULL;

  }
  //mqtt.publish("acknowledge", "Message bien recu"); //Pour le debug
}

/********** BUZZER **************/
//Contrôlé par internet
#define BUZZER_PIN 17

struct Buzzer_s {
  // global info
  int timer;   //Numéro du timer
  int period;  //Période du timer
  int pin;     //Numéro de pin du buzzer
  //Song info
  note_t* melody;   //tableau de la mélodie qu'on jour
  int* octaves;     //Idem pour la hauteur de note
  int* duration;    //Idem pour la durée de note
  int song_index;   //Position au sein des tableaux
  int period_index; //Nombre de périodes écoulées (à comparer au nombre de périodes de la note)
};


note_t f1_melody[] = {
  NOTE_D, NOTE_E, NOTE_F, NOTE_D, NOTE_C, NOTE_C, NOTE_A, NOTE_B,
  NOTE_D, NOTE_E, NOTE_F, NOTE_D, NOTE_C, NOTE_C, NOTE_F, NOTE_G
};

int f1_octaves[] = {
  4, 4, 4, 4, 4, 4, 3, 3, 4, 4, 4, 4, 4, 4, 4, 4
};

int f1_noteDurations[] = { //Exprimé en nombre de périodes de timer
  72, 12, 12, 48, 48, 48, 48, 96, 72, 12, 12, 48, 48, 48, 48, 96
};

note_t android_melody[] = {
  NOTE_B, NOTE_Eb, NOTE_B, NOTE_Bb, NOTE_MAX, NOTE_Fs, NOTE_MAX
};

int android_octaves[] = {
  4, 5, 5, 5, 0, 5, 0
};

int android_noteDurations[] = {
  15, 15, 15, 15, 15, 15, 15
};

/*
//Code initial qui n'est pas multi-tâches

void melody_F1(int index) {
  ledcWriteNote(0, f1_melody[index], f1_octaves[index]);
  delay(200 * f1_noteDurations[index]);
  ledcWriteTone(0, 0);
  delay(8);
}

void melody_android(int index) {
  if (android_octaves[index]) {
    ledcWriteNote(0, android_melody[index], android_octaves[index]);
  }
  delay(150 * android_noteDurations[index]);
  ledcWriteTone(0, 0);
  delay(8);
}
*/

void setup_buzzer(struct Buzzer_s* ctx) {
  ctx->timer = timer_index++;
  ctx->period = 10000;
  ctx->pin = BUZZER_PIN;

  //Initialement, aucune musique
  ctx->melody = NULL; 
  ctx->octaves = NULL;
  ctx->duration = NULL;
  ctx->song_index = 0;
  ctx->period_index = 0;

  //Nécessaire pour faire fonctionner les fonctions de son
  ledcSetup(0, 0, 8);
  ledcAttachPin(BUZZER_PIN, 0);
  analogSetAttenuation(ADC_11db);  // set the ADC attenuation to 11 dB (up to ~3.3V input)
}

void loop_buzzer(struct Buzzer_s* ctx, struct mailbox_s* mb_mqtt) {
  // Update song based on mailboxes
  if (mb_mqtt->state == FULL) {
    switch ((enum song)(mb_mqtt->val)) {
      case F1:
        if (ctx->melody != f1_melody) { //Si on recoit l'ordre de jouer une musique qu'on joue déjà, on ne fait rien
          ctx->melody = f1_melody;
          ctx->octaves = f1_octaves;
          ctx->duration = f1_noteDurations;
          ctx->song_index = 0;
          ctx->period_index = 0;
        }
        break;
      case ANDROID:
        if (ctx->melody != android_melody) { //Si on recoit l'ordre de jouer une musique qu'on joue déjà, on ne fait rien
          ctx->melody = android_melody;
          ctx->octaves = android_octaves;
          ctx->duration = android_noteDurations;
          ctx->song_index = 0;
          ctx->period_index = 0;
        }
        break;
      default:
        ctx->melody = NULL;
        ctx->octaves = NULL;
        ctx->duration = NULL;
        ctx->song_index = 0;
        ctx->period_index = 0;
    }
    mb_mqtt->state = EMPTY;
  }

  // Update currently played sound
  if (waitFor(ctx->timer, ctx->period) != 0) {  //Time to change song (if song is played)
    if (ctx->melody == NULL) {                  //Mute
      ledcWriteTone(0, 0);
      ctx->song_index = 0;
      ctx->period_index = 0;
    } else  //Not idle
    {
      if (ctx->period_index == 0) {   //New note to play
        if (ctx->octaves[ctx->period_index]) ledcWriteNote(0, ctx->melody[ctx->song_index], ctx->octaves[ctx->song_index]);  // Else will stay muted (for android)
        ctx->period_index++;
      } else if (ctx->period_index == ctx->duration[ctx->song_index]) {  //Last period where playing this note
        ledcWriteTone(0, 0); //Separating the notes for clearer sound
        ctx->period_index = 0; //Next period will be a new note
        
        ctx->song_index++;
        ctx->song_index = ctx->song_index % 16; // This way f1 melody will loop without any other code (doesn't work in only 1 line of code)
        if (ctx->melody == android_melody && ctx->song_index == 8) {  // Android melody doesn't loop - go to idle
          ctx->melody = NULL;
          ctx->octaves = NULL;
          ctx->duration = NULL;
        }
      } else ctx->period_index++;  // Note will keep playing without any other input
    }
  }
}


/************ LED ***************/
#define LED_PIN LED_BUILTIN
struct Led_s {
  int timer;                                              // numéro du timer pour cette tâche utilisé par WaitFor
  unsigned long period;                                   // periode de clignotement
  int pin;                                                // numéro de la broche sur laquelle est la LED
  int etat;                                               // etat interne de la led
  int stopped;
}; 

void setup_led( struct Led_s * ctx ) {
  ctx->timer = timer_index++;
  ctx->period = 500000;
  ctx->pin = LED_PIN;
  ctx->etat = 0; //Elle commence éteinte
  ctx->stopped = 0; //Initialement, elle clignote
  pinMode(LED_PIN,OUTPUT);
  digitalWrite(LED_PIN, ctx->etat); //On écrit le 1er ordre
}

void loop_led( struct Led_s * ctx, struct mailbox_s * mb) {
  if (mb-> state == FULL) { // Ordre web pour l'allumer ou l'éteindre
    ctx->stopped = mb->val;
    if (ctx->stopped) digitalWrite(ctx->pin,0); //Eteint immédiatement si demandé
    mb->state=EMPTY;
  }
  if (ctx->stopped || !waitFor(ctx->timer, ctx->period)) return;  // sort s'il y a moins d'une période écoulée ou si on ne clignote pas
  digitalWrite(ctx->pin,ctx->etat);                       // ecriture
  ctx->etat = 1 - ctx->etat;                              // changement d'état
}

/************* BP ***************/
#define BP_PIN 23

struct BP_s {
  int timer;                 //Identifiant - utilisé pour gérer les rebonds
  unsigned long period;      //Délai
  int pin;                   //Broche
  int previous;              //Echantillonnage précédent pour détecter nouvel appui
};

void setup_BP (struct BP_s* ctx) {
  ctx->timer = timer_index++;
  ctx->period = 10000; // Un rebond dure au plus 6.2ms 
  ctx->pin = BP_PIN;
  ctx->previous = 0; 
  pinMode(BP_PIN, INPUT_PULLUP); //Résistance interne de pullup pour le bouton 
}

void loop_BP(struct BP_s * ctx) {
  //Pas besoin d'attendre la mailbox vu qu'on envoie directement en MQTT
  if (!(waitFor(ctx->timer, ctx-> period))) return;
  int read = digitalRead(ctx->pin); //Lecture de la valeur
  if (read != ctx->previous) { //Seulement en cas d'appui (passage à 0), envoyer commande
    ctx->previous = read;
    if (read == 0) {
      mqtt.publish("buzzer_buzzer", "ANDROID");
    }
  }
}

/******* PHOTORESISTANCE ********/
#define PHOTO_PIN 36
struct Lum_s {
  int timer;                 //Identifiant
  unsigned long period;      //Délai
  int pin;                   //Broche
};

void setup_lum (struct Lum_s* ctx) {
  ctx->timer = timer_index++;
  ctx->period = 30000000; //Envoi du niveau de lumière toutes les 30 secondes
  ctx->pin = PHOTO_PIN;
}

void loop_lum(struct Lum_s * ctx) {
  if (waitFor(ctx->timer, ctx->period)) {     //Pas besoin de mailbox, envoi de l'info directement
    char value[10] = {0};
    int val = map(analogRead(ctx->pin), 0, 4095, 100, 0); //On récupère le pourcentage de luminosité
    itoa(val, value, 10);
    mqtt.publish("photo_pir", value); //Envoie la valeur lue associée à l'identifiant de l'ESP qui l'a lue
    Serial.printf("Valeur lue : %s\n", value);
  }
}

/************ PIR *************/
#define PIR_PIN 13
struct Pir_s {
  int timer;                 //Identifiant
  unsigned long period;      //Délai
  int pin;                   //Broche
  int previous;              //Echantillonnage précédent pour détecter nouvelle valeur
};

void setup_pir (struct Pir_s* ctx) {
  pinMode(PIR_PIN, INPUT_PULLUP); //Internet dit d'utiliser un pullup
  ctx->timer = timer_index++;
  ctx->period = 5000000; //Envoi de la présence détectée toutes les 5 secondes
  ctx->pin = PIR_PIN;
  ctx->previous = 0;
}

void loop_pir(struct Pir_s * ctx) {
  int read = digitalRead(ctx->pin);
  Serial.printf("Valeur PIR : %i\n", read);
  if (read != ctx->previous && waitFor(ctx->timer, ctx->period)) { //Si on a une valeur différente et que la période est ok
    ctx->previous = read;
    if (read == 1) mqtt.publish ("buzzer_buzzer", "F1");
  }
}

/************ OLED **************/

void setup_OLED () {
  // Init oled
  Wire.begin(4, 15);
  Serial.begin(115200);
  display.begin(SSD1306_SWITCHCAPVCC, 0x3C); // Penser à changer l'adresse !

  display.setTextSize(3);      
  display.setTextColor(WHITE); // Draw white text
  display.setCursor(0, 0);     // Start at top-left corner
  display.cp437(true);         // Use full 256 char 'Code Page 437' font
  display.clearDisplay();      //Nettoie l'affichage
  display.setCursor(0, 0);     //Remet le curseur au début
  display.display();           //Met en oeuvre les commandes
}

void loop_OLED (struct mailbox_string_s * mb) {
    display.clearDisplay();      //Nettoie l'affichage
    display.setCursor(0, 0);     //Remet le curseur au début
    display.printf(mb->val);     //Affiche le texte demandé
    display.display();
    mb->state=EMPTY;
  }
}

/************ MAIN **************/
struct Buzzer_s Buzzer1; // Buzzer
struct Pir_s Pir1;       // PIR
struct Led_s Led1;       // Clignotement de la LED
struct BP_s Bp1;         // Lecture du bouton poussoir
struct Lum_s Lum1;       //Photorésistance

void setup() {
  Serial.begin(115200);
  setup_buzzer(&Buzzer1);
  setup_pir(&Pir1);
  setup_led(&Led1);
  setup_BP(&Bp1);
  setup_lum(&Lum1);
  setup_OLED();

  //Init connexion and subscriptions
  wifi_connect();
  while (!mqtt_connect()); //On retente tant qu'on n'y arrive pas
  while (!mqtt_subscribe("buzzer_pir")); // idem
  while (!mqtt_subscribe("led_pir")); // idem
  while (!mqtt_subscribe("oled_pir")); // idem
}

void loop() {
  mqtt.loop();
  loop_BP(&Bp1);
  loop_pir(&Pir1);
  loop_led(&Led1, &mqtt2led);
  loop_buzzer(&Buzzer1, &mqtt2buzzer);
  loop_lum(&Lum1);
  loop_OLED(&mqtt2oled);
}

//--------- Gestion des interruptions au clavier (pour debug)
void serialEvent() {
  char val = Serial.read();

  Bouton de la ESP32 devrait fonctionner, plus besoin du S
  if (val == 's') {
    Serial.print("sending stop");
    bp2buzzer.state = FULL;
  }
  if (val == 'l') {
    Serial.print("changing led");
    mqtt2led.state = FULL; 
  }
}
