// ============================================================
//  PROJETO: Fatal Automation - Empilhadeira ESP32 DevKit V1
//  Modulos: DHT22, Servo SG90 (garfo), Ponte H L298N (2 motores),
//           Fins de curso (reed), Botao de emergencia, RFID RC522,
//           Buzzer, LEDs, Radar HC-SR04, Dabble (Bluetooth), API Wi-Fi
// ============================================================

#define CUSTOM_SETTINGS
#define INCLUDE_GAMEPAD_MODULE
#include <DabbleESP32.h>
#include <DHT.h>
#include <ESP32Servo.h>
#include <SPI.h>
#include <MFRC522.h>

#include <WiFi.h>
#include <HTTPClient.h>

#include "secrets.h"  // WIFI_SSID, WIFI_PASSWORD, API_URL, CONDUTOR

// ============================================================
//  PINOS (conforme planilha)
// ============================================================

// DHT22
#define DHTPIN 21
#define DHTTYPE DHT22

// Servo SG90 (garfo)
const int SERVO_PIN = 22;

// Ponte H L298N
const int MOTOR_DIR_IN1 = 26;  // Lado DIREITO
const int MOTOR_DIR_IN2 = 27;  // Lado DIREITO
const int MOTOR_ESQ_IN3 = 14;  // Lado ESQUERDO
const int MOTOR_ESQ_IN4 = 12;  // Lado ESQUERDO

// Sensores industriais / seguranca (somente entrada no ESP32)
const int FIM_CURSO_SUP = 34;      // Reed rele garfo SUPERIOR (contato NO)
const int FIM_CURSO_INF = 35;      // Reed rele garfo INFERIOR (contato NO)
const int BOTAO_EMERGENCIA = 39;   // Botao parada de emergencia (contato NO)

// RFID RC522
const int RFID_MISO = 19;
const int RFID_SCK  = 18;
const int RFID_SS   = 5;
const int RFID_MOSI = 23;
const int RFID_RST  = 13;

// Buzzer, LEDs e radar
const int BUZZER_PIN       = 15;
const int LED_AMARELO_DIR  = 4;
const int LED_AMARELO_ESQ  = 32;
const int LED_VERDE        = 2;   // Maquina ligada
const int TRIG_PIN         = 16;
const int ECHO_PIN         = 17;

// ============================================================
//  CONFIGURACOES
// ============================================================

// Nivel logico lido quando o contato NO esta FECHADO.
// Ligacao esperada: contato entre 3V3 e o GPIO + resistor 10k do GPIO para GND
// (GPIO 34, 35 e 39 NAO tem pull-up/pull-down interno).
// Se ligar ao contrario (contato para GND + pull-up externo), troque para LOW.
const int NIVEL_ATIVO = HIGH;

// Distancia (cm) abaixo da qual a empilhadeira NAO avanca
const long DIST_PARADA_FRENTE = 15;

// Cartoes RFID autorizados. Para descobrir o UID de um cartao,
// aproxime-o do leitor e veja o Serial Monitor.
struct Cartao {
  const char* uid;
  const char* nome;
};
const Cartao CARTOES[] = {
  {"A1B2C3D4", "Condutor 1"},
  {"11223344", "Condutor 2"},
};
const int QTD_CARTOES = sizeof(CARTOES) / sizeof(CARTOES[0]);

// ============================================================
//  REDE E API
// ============================================================
const char* ssid = WIFI_SSID;
const char* password = WIFI_PASSWORD;
String URL_API = API_URL;

const long intervaloEnvio = 15000;  // envia a cada 15 s

// ============================================================
//  OBJETOS E VARIAVEIS GLOBAIS
// ============================================================
DHT dht(DHTPIN, DHTTYPE);
Servo meuServo;
MFRC522 rfid(RFID_SS, RFID_RST);

// DHT22
unsigned long ultimoTempoDHT = 0;
const long intervaloDHT = 2000;
float temperatura = 20.0;
float umidade = 0.0;

// Radar
long distanciaAtual = 9999;
unsigned long ultimoRadar = 0;
int radarNivel = 0;
bool radarTom = false;
int radarFreq = 0;

// Servo
int anguloServo = 90;

// Estado da maquina
bool maquinaLigada = false;
bool emergencia = false;

// Bipes de feedback (RFID, rearme)
int bipesRestantes = 0;
bool bipeLigado = false;
int freqBipe = 0;
unsigned long tBipe = 0;

// Dados compartilhados com a task da API (core 0)
struct DadosAPI {
  float temp;
  float umid;
  long dist;
  char condutor[40];
};
DadosAPI dadosAPI;
portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;

// ============================================================
//  MOTORES (PONTE H)
// ============================================================
// dir: 1 = frente, -1 = re, 0 = parado
void motorDireito(int dir) {
  digitalWrite(MOTOR_DIR_IN1, dir > 0 ? HIGH : LOW);
  digitalWrite(MOTOR_DIR_IN2, dir < 0 ? HIGH : LOW);
}

void motorEsquerdo(int dir) {
  digitalWrite(MOTOR_ESQ_IN3, dir > 0 ? HIGH : LOW);
  digitalWrite(MOTOR_ESQ_IN4, dir < 0 ? HIGH : LOW);
}

void pararMotores() {
  motorDireito(0);
  motorEsquerdo(0);
}

// D-pad do Dabble: cima/baixo = frente/re, esq/dir = curva ou giro no eixo
void controlarMovimento() {
  if (!maquinaLigada || emergencia) {
    pararMotores();
    return;
  }

  int avanco = (GamePad.isUpPressed() ? 1 : 0) - (GamePad.isDownPressed() ? 1 : 0);
  int giro   = (GamePad.isRightPressed() ? 1 : 0) - (GamePad.isLeftPressed() ? 1 : 0);

  // Anti-colisao: nao deixa avancar com obstaculo muito proximo
  if (avanco > 0 && distanciaAtual < DIST_PARADA_FRENTE) {
    avanco = 0;
  }

  int esq = 0, dir = 0;
  if (avanco != 0) {
    esq = avanco;
    dir = avanco;
    if (giro < 0) esq = 0;  // curva para a esquerda: roda esquerda para
    if (giro > 0) dir = 0;  // curva para a direita: roda direita para
  } else if (giro != 0) {
    esq = giro;             // giro no proprio eixo
    dir = -giro;
  }

  motorEsquerdo(esq);
  motorDireito(dir);
}

// ============================================================
//  GARFO (SERVO + FINS DE CURSO)
// ============================================================
void controlarGarfo() {
  if (!maquinaLigada || emergencia) return;

  int sentido = 0;
  int passo = 1;
  if (GamePad.isCirclePressed())        { sentido = 1;  passo = 4; }  // sobe rapido
  else if (GamePad.isTrianglePressed()) { sentido = 1;  passo = 1; }  // sobe devagar
  else if (GamePad.isSquarePressed())   { sentido = -1; passo = 4; }  // desce rapido
  else if (GamePad.isCrossPressed())    { sentido = -1; passo = 1; }  // desce devagar

  if (sentido == 0) return;

  static unsigned long ultimoServo = 0;
  unsigned long intervalo = (passo == 4) ? 10 : 20;
  if (millis() - ultimoServo < intervalo) return;
  ultimoServo = millis();

  bool fimSuperior = digitalRead(FIM_CURSO_SUP) == NIVEL_ATIVO;
  bool fimInferior = digitalRead(FIM_CURSO_INF) == NIVEL_ATIVO;

  if (sentido > 0 && !fimSuperior) {
    anguloServo = min(180, anguloServo + passo);
    meuServo.write(anguloServo);
  } else if (sentido < 0 && !fimInferior) {
    anguloServo = max(0, anguloServo - passo);
    meuServo.write(anguloServo);
  }
}

// ============================================================
//  BOTAO DE EMERGENCIA (com debounce)
// ============================================================
bool lerBotaoEmergencia() {
  static bool estado = false;
  static bool ultimaLeitura = false;
  static unsigned long tMudanca = 0;

  bool leitura = (digitalRead(BOTAO_EMERGENCIA) == NIVEL_ATIVO);
  if (leitura != ultimaLeitura) {
    tMudanca = millis();
    ultimaLeitura = leitura;
  }
  if (millis() - tMudanca >= 30) {
    estado = leitura;
  }
  return estado;
}

void tratarEmergencia() {
  bool botao = lerBotaoEmergencia();

  if (botao && !emergencia) {
    emergencia = true;
    maquinaLigada = false;
    pararMotores();
    Serial.println("!!! EMERGENCIA ACIONADA !!!");
  }

  // Rearme: soltar o botao + apertar START no Dabble
  if (emergencia && !botao && GamePad.isStartPressed()) {
    emergencia = false;
    iniciarBipes(2, 1500);
    Serial.println("Emergencia rearmada. Passe o cartao para ligar a maquina.");
  }
}

// ============================================================
//  RFID
// ============================================================
int buscarCartao(const String& uid) {
  for (int i = 0; i < QTD_CARTOES; i++) {
    if (uid.equalsIgnoreCase(CARTOES[i].uid)) return i;
  }
  return -1;
}

void definirCondutor(const char* nome) {
  portENTER_CRITICAL(&mux);
  strncpy(dadosAPI.condutor, nome, sizeof(dadosAPI.condutor) - 1);
  dadosAPI.condutor[sizeof(dadosAPI.condutor) - 1] = '\0';
  portEXIT_CRITICAL(&mux);
}

void lerRFID() {
  static unsigned long ultimaVerificacao = 0;
  static unsigned long ultimoCartao = 0;

  if (millis() - ultimaVerificacao < 100) return;
  ultimaVerificacao = millis();

  if (!rfid.PICC_IsNewCardPresent()) return;
  if (!rfid.PICC_ReadCardSerial()) return;

  String uid = "";
  for (byte i = 0; i < rfid.uid.size; i++) {
    if (rfid.uid.uidByte[i] < 0x10) uid += "0";
    uid += String(rfid.uid.uidByte[i], HEX);
  }
  uid.toUpperCase();

  rfid.PICC_HaltA();
  rfid.PCD_StopCrypto1();

  // Evita ler o mesmo cartao varias vezes seguidas
  if (millis() - ultimoCartao < 1500) return;
  ultimoCartao = millis();

  Serial.print("Cartao lido: ");
  Serial.println(uid);

  int idx = buscarCartao(uid);
  if (idx < 0) {
    Serial.println("Cartao NAO autorizado.");
    iniciarBipes(3, 400);
    return;
  }

  if (emergencia) {
    Serial.println("Emergencia ativa: libere o botao e aperte START no Dabble.");
    iniciarBipes(2, 400);
    return;
  }

  if (!maquinaLigada) {
    maquinaLigada = true;
    definirCondutor(CARTOES[idx].nome);
    Serial.print("Maquina LIGADA. Condutor: ");
    Serial.println(CARTOES[idx].nome);
    iniciarBipes(2, 2000);
  } else {
    maquinaLigada = false;
    pararMotores();
    Serial.println("Maquina DESLIGADA.");
    iniciarBipes(1, 1500);
  }
}

// ============================================================
//  SENSORES
// ============================================================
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

void lerSensores() {
  lerDHT();

  if (millis() - ultimoRadar >= 60) {
    ultimoRadar = millis();
    distanciaAtual = lerDistancia(temperatura);
  }

  portENTER_CRITICAL(&mux);
  dadosAPI.temp = temperatura;
  dadosAPI.umid = umidade;
  dadosAPI.dist = distanciaAtual;
  portEXIT_CRITICAL(&mux);
}

// ============================================================
//  RADAR (sem delay): calcula nivel, frequencia e ritmo do bip
// ============================================================
void atualizarRadar() {
  static bool tomLigado = false;
  static unsigned long t = 0;

  long d = distanciaAtual;
  int freq = 0, tempoLigado = 0, atraso = 0;

  if (d > 40) {
    radarNivel = 0;
  } else if (d > 25) {
    radarNivel = 1;
    freq = map(constrain(d, 26, 40), 26, 40, 3200, 3000);
    atraso = map(constrain(d, 26, 40), 26, 40, 150, 300);
    tempoLigado = 40;
  } else if (d >= 15) {
    radarNivel = 2;
    freq = map(d, 15, 25, 3800, 3300);
    atraso = map(d, 15, 25, 40, 140);
    tempoLigado = 40;
  } else {
    radarNivel = 3;
    long dd = constrain(d, 0, 14);
    freq = map(dd, 0, 14, 4000, 3800);
    atraso = map(dd, 0, 14, 10, 80);
    tempoLigado = 30;
  }

  if (radarNivel == 0) {
    tomLigado = false;
    radarTom = false;
    return;
  }

  unsigned long agora = millis();
  if (tomLigado) {
    if (agora - t >= (unsigned long)tempoLigado) {
      tomLigado = false;
      t = agora;
    }
  } else {
    if (agora - t >= (unsigned long)atraso) {
      tomLigado = true;
      t = agora;
    }
  }

  radarFreq = freq;
  radarTom = tomLigado;
}

// ============================================================
//  BUZZER E LEDS
// ============================================================
void setTom(int freq) {
  static int freqAtual = 0;
  if (freq == freqAtual) return;
  freqAtual = freq;
  if (freq > 0) tone(BUZZER_PIN, freq);
  else noTone(BUZZER_PIN);
}

void iniciarBipes(int quantidade, int freq) {
  bipesRestantes = quantidade;
  freqBipe = freq;
  bipeLigado = false;
  tBipe = millis() - 100;  // comeca imediatamente
}

// Prioridade: emergencia > feedback (RFID) > radar
void atualizarBuzzer() {
  if (emergencia) {
    setTom(((millis() / 250) % 2 == 0) ? 2500 : 0);
    return;
  }

  if (bipesRestantes > 0) {
    if (millis() - tBipe >= 100) {
      tBipe = millis();
      if (!bipeLigado) {
        bipeLigado = true;
        setTom(freqBipe);
      } else {
        bipeLigado = false;
        setTom(0);
        bipesRestantes--;
      }
    }
    return;
  }

  setTom(radarTom ? radarFreq : 0);
}

void atualizarLeds() {
  bool dir, esq;

  if (emergencia) {
    bool fase = ((millis() / 250) % 2 == 0);
    dir = fase;
    esq = !fase;  // amarelos alternando
  } else {
    dir = (radarNivel >= 1);
    esq = (radarNivel >= 2);
    if (radarNivel == 3) {
      dir = radarTom;
      esq = radarTom;
    }
  }

  digitalWrite(LED_AMARELO_DIR, dir ? HIGH : LOW);
  digitalWrite(LED_AMARELO_ESQ, esq ? HIGH : LOW);
  digitalWrite(LED_VERDE, (maquinaLigada && !emergencia) ? HIGH : LOW);
}

// ============================================================
//  API (roda em task separada no core 0 para nao travar o loop)
// ============================================================
void enviarParaAPI(const DadosAPI& d) {
  if (WiFi.status() == WL_CONNECTED) {
    HTTPClient http;
    http.setTimeout(2000);
    http.begin(URL_API);
    http.addHeader("Content-Type", "application/json");

    String payload = "{";
    payload += "\"condutor\":\"" + String(d.condutor) + "\",";
    payload += "\"temp\":" + String(d.temp, 2) + ",";
    payload += "\"umid\":" + String(d.umid, 2) + ",";
    payload += "\"dist\":" + String(d.dist);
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

void taskAPI(void* parametro) {
  for (;;) {
    vTaskDelay(intervaloEnvio / portTICK_PERIOD_MS);

    DadosAPI copia;
    portENTER_CRITICAL(&mux);
    copia = dadosAPI;
    portEXIT_CRITICAL(&mux);

    enviarParaAPI(copia);
  }
}

// ============================================================
//  SETUP
// ============================================================
void setup() {
  // Garante motores parados o mais cedo possivel
  pinMode(MOTOR_DIR_IN1, OUTPUT);
  pinMode(MOTOR_DIR_IN2, OUTPUT);
  pinMode(MOTOR_ESQ_IN3, OUTPUT);
  pinMode(MOTOR_ESQ_IN4, OUTPUT);
  pararMotores();

  Serial.begin(115200);

  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(LED_VERDE, OUTPUT);
  pinMode(LED_AMARELO_DIR, OUTPUT);
  pinMode(LED_AMARELO_ESQ, OUTPUT);

  pinMode(FIM_CURSO_SUP, INPUT);
  pinMode(FIM_CURSO_INF, INPUT);
  pinMode(BOTAO_EMERGENCIA, INPUT);

  // Servo
  ESP32PWM::allocateTimer(0);
  meuServo.setPeriodHertz(50);
  meuServo.attach(SERVO_PIN, 500, 2400);
  meuServo.write(anguloServo);

  // DHT22
  dht.begin();

  // RFID
  SPI.begin(RFID_SCK, RFID_MISO, RFID_MOSI, RFID_SS);
  rfid.PCD_Init();
  Serial.print("RFID RC522 versao: 0x");
  Serial.println(rfid.PCD_ReadRegister(rfid.VersionReg), HEX);

  // Dados iniciais da API
  dadosAPI.temp = temperatura;
  dadosAPI.umid = umidade;
  dadosAPI.dist = distanciaAtual;
  definirCondutor(CONDUTOR);

  // Wi-Fi (desiste apos 20 s para a empilhadeira funcionar offline)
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

  // Bluetooth Dabble
  Dabble.begin("fatal_automation");

  // Task de envio para a API no core 0
  xTaskCreatePinnedToCore(taskAPI, "taskAPI", 8192, NULL, 1, NULL, 0);

  Serial.println("Sistema pronto. Passe um cartao autorizado para ligar a maquina.");
}

// ============================================================
//  LOOP
// ============================================================
void loop() {
  Dabble.processInput();

  tratarEmergencia();
  lerSensores();
  lerRFID();
  atualizarRadar();

  controlarMovimento();
  controlarGarfo();

  atualizarBuzzer();
  atualizarLeds();
}
