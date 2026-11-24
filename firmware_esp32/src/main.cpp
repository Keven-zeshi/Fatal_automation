#define CUSTOM_SETTINGS
#define INCLUDE_GAMEPAD_MODULE
#include <DabbleESP32.h>
#include <DHT.h>
#include <ESP32Servo.h>

#include <WiFi.h>
#include <HTTPClient.h>

#include "secrets.h"  // WIFI_SSID, WIFI_PASSWORD, API_URL, CONDUTOR (copie de secrets.h.example)

// --- CONFIGURACAO DE REDE E API LOCAL (MYSQL VIA BACKEND) ---
const char* ssid = WIFI_SSID;
const char* password = WIFI_PASSWORD;
String URL_API = API_URL;
String condutor = CONDUTOR;

// Definicao dos pinos do sensor ultrassonico e buzzer
const int TRIG_PIN = 16;
const int ECHO_PIN = 17;
const int BUZZER_PIN = 18;

// Definicao dos pinos dos LEDs
const int LED_VERDE = 2;     // D2
const int LED_AMARELO1 = 13; // Pino 13
const int LED_AMARELO2 = 15; // Pino 15

// Definicao do pino do Servo Motor
const int SERVO_PIN = 22;    // GPIO 22

// Definicao do pino e tipo do sensor DHT22
#define DHTPIN 21
#define DHTTYPE DHT22
DHT dht(DHTPIN, DHTTYPE);

Servo meuServo;

// Variaveis do DHT22 e envio HTTP
unsigned long ultimoTempoDHT = 0;
const long intervaloDHT = 2000;
float temperatura = 20.0;
float umidade = 0.0;

unsigned long ultimoEnvioAPI = 0;
const long intervaloEnvio = 15000; // Envia a cada 15 segundos (15000 ms)

// Variavel de controle do angulo do servo via Bluetooth
int anguloServo = 90;

void setup() {
  Serial.begin(115200);
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(LED_VERDE, OUTPUT);
  pinMode(LED_AMARELO1, OUTPUT);
  pinMode(LED_AMARELO2, OUTPUT);

  // Inicializacao do Servo Motor
  ESP32PWM::allocateTimer(0);
  meuServo.setPeriodHertz(50);
  meuServo.attach(SERVO_PIN, 500, 2400);
  meuServo.write(anguloServo);

  // Inicializa o sensor DHT22
  dht.begin();

  // --- CONECTANDO AO WI-FI (desiste apos 20s para a empilhadeira funcionar offline) ---
  Serial.print("Conectando ao Wi-Fi: ");
  Serial.println(ssid);
  WiFi.begin(ssid, password);

  unsigned long inicioWifi = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - inicioWifi < 20000) {
    delay(500);
    Serial.print(".");
  }
  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\nWi-Fi Conectado!");
    Serial.print("IP do ESP32: ");
    Serial.println(WiFi.localIP());
  } else {
    Serial.println("\nSem Wi-Fi: seguindo offline (tenta reconectar no envio).");
  }

  // Inicializa o Bluetooth do Dabble
  Dabble.begin("fatal_automation");
}

void lerDHT() {
  unsigned long tempoAtual = millis();
  if (tempoAtual - ultimoTempoDHT >= intervaloDHT) {
    ultimoTempoDHT = tempoAtual;
    float t = dht.readTemperature();
    float h = dht.readHumidity();

    if (!isnan(t) && !isnan(h)) {
      temperatura = t;
      umidade = h;
    } else {
      Serial.println("Falha ao ler o sensor DHT22!");
    }
  }
}

long lerDistancia(float temp) {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  long duracao = pulseIn(ECHO_PIN, HIGH, 30000);
  if (duracao == 0) {
    return 9999;
  }

  float velocidadeSom = (331.4 + (0.6 * temp)) / 10000.0;
  return (duracao * velocidadeSom) / 2.0;
}

void enviarParaAPI(float t, float u, long d) {
  if (WiFi.status() == WL_CONNECTED) {
    HTTPClient http;
    http.setTimeout(2000); // timeout menor: o POST bloqueia o loop (radar/servo)
    http.begin(URL_API);
    http.addHeader("Content-Type", "application/json");

    String payload = "{";
    payload += "\"condutor\":\"" + condutor + "\",";
    payload += "\"temp\":" + String(t, 2) + ",";
    payload += "\"umid\":" + String(u, 2) + ",";
    payload += "\"dist\":" + String(d);
    payload += "}";

    Serial.print("Enviando POST para: ");
    Serial.println(URL_API);
    Serial.println("Payload: " + payload);

    int codigoResposta = http.POST(payload);

    if (codigoResposta > 0) {
      Serial.print("Resposta HTTP: ");
      Serial.println(codigoResposta);
      String respostaCorpo = http.getString();
      if (respostaCorpo.length() > 0) {
        Serial.println("Retorno: " + respostaCorpo);
      }
    } else {
      Serial.print("Falha no HTTP POST: ");
      Serial.println(http.errorToString(codigoResposta));
    }

    http.end();
  } else {
    Serial.println("Wi-Fi desconectado, tentando reconectar...");
    WiFi.begin(ssid, password);
  }
}

void loop() {
  // ----------------------------------------------------
  // CONTROLE DO SERVO MOTOR VIA BLUETOOTH (DABBLE)
  // ----------------------------------------------------
  Dabble.processInput();

  // TRIANGULO: Gira para CIMA DEVAGAR
  if (GamePad.isTrianglePressed()) {
    if (anguloServo < 180) {
      anguloServo += 1;
      meuServo.write(anguloServo);
      delay(20);
    }
  }

  // BOLINHA: Gira para CIMA RAPIDO
  if (GamePad.isCirclePressed()) {
    if (anguloServo < 180) {
      anguloServo += 4;
      if (anguloServo > 180) anguloServo = 180;
      meuServo.write(anguloServo);
      delay(10);
    }
  }

  // X (CROSS): Gira para BAIXO DEVAGAR
  if (GamePad.isCrossPressed()) {
    if (anguloServo > 0) {
      anguloServo -= 1;
      meuServo.write(anguloServo);
      delay(20);
    }
  }

  // QUADRADO: Gira para BAIXO RAPIDO
  if (GamePad.isSquarePressed()) {
    if (anguloServo > 0) {
      anguloServo -= 4;
      if (anguloServo < 0) anguloServo = 0;
      meuServo.write(anguloServo);
      delay(10);
    }
  }

  // ----------------------------------------------------
  // LEITURA DOS SENSORES
  // ----------------------------------------------------
  lerDHT();
  long distancia = lerDistancia(temperatura);

  // ----------------------------------------------------
  // GATILHO DE ENVIO PARA A API (A CADA 15 SEGUNDOS)
  // ----------------------------------------------------
  if (millis() - ultimoEnvioAPI >= intervaloEnvio) {
    ultimoEnvioAPI = millis();
    enviarParaAPI(temperatura, umidade, distancia);
  }

  // ----------------------------------------------------
  // LOGICA DO RADAR / DISTANCIA (LEDS E BUZZER)
  // ----------------------------------------------------
  if (distancia > 40) {
    noTone(BUZZER_PIN);
    digitalWrite(LED_VERDE, LOW);
    digitalWrite(LED_AMARELO1, LOW);
    digitalWrite(LED_AMARELO2, LOW);
    delay(50);
  }
  else if (distancia > 25 && distancia <= 40) {
    int freq = map(distancia, 26, 40, 3200, 3000);
    int atraso = map(distancia, 26, 40, 150, 300);
    tone(BUZZER_PIN, freq);
    digitalWrite(LED_AMARELO1, HIGH);
    digitalWrite(LED_AMARELO2, LOW);
    digitalWrite(LED_VERDE, LOW);
    delay(40);
    noTone(BUZZER_PIN);
    delay(atraso);
  }
  else if (distancia >= 15 && distancia <= 25) {
    int freq = map(distancia, 15, 25, 3800, 3300);
    int atraso = map(distancia, 15, 25, 40, 140);
    tone(BUZZER_PIN, freq);
    digitalWrite(LED_AMARELO1, HIGH);
    digitalWrite(LED_AMARELO2, HIGH);
    digitalWrite(LED_VERDE, LOW);
    delay(40);
    noTone(BUZZER_PIN);
    delay(atraso);
  }
  else if (distancia < 15) {
    int freq = map(distancia, 0, 14, 4000, 3800);
    int atraso = map(distancia, 0, 14, 10, 80);
    tone(BUZZER_PIN, freq);
    digitalWrite(LED_AMARELO1, HIGH);
    digitalWrite(LED_AMARELO2, HIGH);
    digitalWrite(LED_VERDE, HIGH);
    delay(30);
    noTone(BUZZER_PIN);
    digitalWrite(LED_AMARELO1, LOW);
    digitalWrite(LED_AMARELO2, LOW);
    digitalWrite(LED_VERDE, LOW);
    delay(atraso);
  }
}
