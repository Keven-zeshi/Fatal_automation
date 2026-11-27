# 🔌 Fatal Automation — Guia de Ligações (ESP32 DevKit V1)

Guia de montagem para conferir **qual cabo vai em qual pino**. Siga a ordem: alimentação → módulos → checklist final.

> ⚠️ **Antes de começar:** desligue tudo da energia enquanto monta. Todos os GNDs precisam estar **interligados** (ESP32, L298N, servo, bateria, sensores).

---

## 1. Visão geral dos pinos (ordem por GPIO)

| GPIO | Componente | Função | Direção |
|:----:|------------|--------|:-------:|
| 2 | LED Verde | Máquina ligada | Saída |
| 4 | LED Amarelo Direito | Radar / emergência | Saída |
| 5 | RFID RC522 | SS (SDA) | Saída |
| 12 | L298N | IN4 (motor esquerdo) | Saída |
| 13 | RFID RC522 | RST | Saída |
| 14 | L298N | IN3 (motor esquerdo) | Saída |
| 15 | Buzzer | Sinal (PWM) | Saída |
| 16 | HC-SR04 | TRIG | Saída |
| 17 | HC-SR04 | ECHO (**com divisor de tensão**) | Entrada |
| 18 | RFID RC522 | SCK | Saída |
| 19 | RFID RC522 | MISO | Entrada |
| 21 | DHT22 | Dados | Entrada |
| 22 | Servo SG90 | Sinal (garfo) | Saída |
| 23 | RFID RC522 | MOSI | Saída |
| 25 | — | *Vago (reserva p/ ENA do L298N)* | — |
| 26 | L298N | IN1 (motor direito) | Saída |
| 27 | L298N | IN2 (motor direito) | Saída |
| 32 | LED Amarelo Esquerdo | Radar / emergência | Saída |
| 33 | — | *Vago (reserva p/ ENB do L298N)* | — |
| 34 | Reed relé | Fim de curso **SUPERIOR** | Entrada* |
| 35 | Reed relé | Fim de curso **INFERIOR** | Entrada* |
| 39 | Botão | Parada de **EMERGÊNCIA** | Entrada* |

\* GPIOs 34, 35 e 39 são **somente entrada** e **não têm pull-up/pull-down interno** → precisam de resistor externo (ver seção 4).

---

## 2. Alimentação geral

```
Bateria / Fonte ──► L298N (12V)
                      │
                      ├─ GND ───────────┬──► GND do ESP32
                      │                 ├──► GND do Servo
                      │                 └──► GND de todos os módulos
                      │
                      └─ 5V (saída, com jumper 5V-EN) ──► VIN do ESP32 + Servo + HC-SR04
```

| Trilho | Origem | Alimenta |
|--------|--------|----------|
| **VIN / 5V** | Saída 5V do L298N (ou fonte 5V) | ESP32 (VIN), Servo SG90, HC-SR04 |
| **3V3** | Pino 3V3 do ESP32 | DHT22, RFID RC522, fins de curso, botão de emergência |
| **GND** | Comum a tudo | Todos os componentes |

> 💡 **Dica:** o servo gera picos de corrente. Coloque um capacitor de **470 µF** entre 5V e GND perto dele. Se o ESP32 reiniciar quando o servo mexer, use uma fonte 5V separada para o servo (mantendo o GND comum).

> ❌ **O RFID RC522 funciona SOMENTE com 3,3 V.** Ligar no 5V queima o módulo.

---

## 3. Ligação módulo por módulo

### 3.1 Ponte H L298N + Motores

| L298N | ESP32 | Observação |
|-------|:-----:|------------|
| IN1 | GPIO 26 | Motor **direito** |
| IN2 | GPIO 27 | Motor **direito** |
| IN3 | GPIO 14 | Motor **esquerdo** |
| IN4 | GPIO 12 | Motor **esquerdo** |
| ENA | — | Manter o **jumper** colocado |
| ENB | — | Manter o **jumper** colocado |
| GND | GND | GND comum |
| +12V | Bateria (+) | Alimentação dos motores |
| OUT1 / OUT2 | Motor direito | Se girar ao contrário, inverta os fios |
| OUT3 / OUT4 | Motor esquerdo | Se girar ao contrário, inverta os fios |

> ⚠️ **GPIO 12** é pino de boot do ESP32. Se o ESP32 não iniciar ou não aceitar upload, **desconecte o fio do IN4 temporariamente**.

---

### 3.2 Servo Motor SG90 (garfo)

| Fio do servo | Cor típica | Liga em |
|--------------|:----------:|---------|
| Sinal | Laranja / Amarelo | **GPIO 22** |
| VCC | Vermelho | **5V (VIN)** |
| GND | Marrom / Preto | **GND** |

---

### 3.3 Sensor DHT22 (temperatura e umidade)

| DHT22 | Liga em |
|-------|---------|
| VCC (pino 1) | **3V3** |
| DATA (pino 2) | **GPIO 21** |
| NC (pino 3) | Não conectar |
| GND (pino 4) | **GND** |

> Se for o sensor "pelado" (4 pinos, sem placa), coloque um resistor de **10 kΩ entre DATA e 3V3**. Módulos com 3 pinos já têm esse resistor.

---

### 3.4 Sensor de distância HC-SR04 (radar)

| HC-SR04 | Liga em |
|---------|---------|
| VCC | **5V (VIN)** |
| TRIG | **GPIO 16** |
| ECHO | **GPIO 17** → **através do divisor de tensão** (abaixo) |
| GND | **GND** |

**Divisor de tensão no ECHO** (o ECHO manda 5V e o ESP32 suporta só 3,3V):

```
ECHO ──[ 1 kΩ ]──┬──► GPIO 17
                 │
              [ 2 kΩ ]
                 │
                GND
```

---

### 3.5 Fins de curso do garfo (Reed relé, contato NO)

Cada reed tem 2 terminais. Ligue assim, **um de cada vez**:

```
3V3 ──────[ Reed ]──────┬──► GPIO 34 (ou 35)
                        │
                     [ 10 kΩ ]
                        │
                       GND
```

| Sensor | GPIO | Quando fecha |
|--------|:----:|--------------|
| Reed **SUPERIOR** | **34** | Garfo no topo → bloqueia subir |
| Reed **INFERIOR** | **35** | Garfo embaixo → bloqueia descer |

---

### 3.6 Botão de parada de emergência (contato NO)

Mesma ligação dos fins de curso:

```
3V3 ──────[ Botão NO ]──────┬──► GPIO 39
                            │
                         [ 10 kΩ ]
                            │
                           GND
```

---

### 3.7 Leitor RFID RC522

| RC522 | ESP32 |
|-------|:-----:|
| **3.3V** | **3V3** (⚠️ nunca 5V) |
| GND | GND |
| RST | GPIO 13 |
| IRQ | **Não conectar** |
| MISO | GPIO 19 |
| MOSI | GPIO 23 |
| SCK | GPIO 18 |
| SDA (SS) | GPIO 5 |

---

### 3.8 Buzzer

| Buzzer | Liga em |
|--------|---------|
| Positivo (+) | **GPIO 15** |
| Negativo (−) | **GND** |

> Use buzzer **passivo**. O buzzer ativo emite um único tom e o radar (que varia a frequência) perde o efeito.

---

### 3.9 LEDs

Todos com **resistor de 220 Ω** em série:

```
GPIO ──[ 220 Ω ]──►|── GND
                  (LED: perna longa/ânodo para o resistor)
```

| LED | GPIO | Função |
|-----|:----:|--------|
| 🟢 Verde | **2** | Máquina ligada |
| 🟡 Amarelo direito | **4** | Radar (nível 1, 2 e 3) / emergência |
| 🟡 Amarelo esquerdo | **32** | Radar (nível 2 e 3) / emergência |

---

## 4. Resumo dos resistores usados

| Onde | Valor | Quantidade |
|------|:-----:|:----------:|
| LEDs (em série) | 220 Ω | 3 |
| Divisor ECHO (série) | 1 kΩ | 1 |
| Divisor ECHO (para GND) | 2 kΩ | 1 |
| Pull-down reed superior (GPIO 34) | 10 kΩ | 1 |
| Pull-down reed inferior (GPIO 35) | 10 kΩ | 1 |
| Pull-down botão emergência (GPIO 39) | 10 kΩ | 1 |
| Pull-up DHT22 (só se sensor sem placa) | 10 kΩ | 0 ou 1 |

---

## 5. Controles no app Dabble (Gamepad)

| Botão | Ação |
|-------|------|
| ⬆️ Cima | Frente |
| ⬇️ Baixo | Ré |
| ⬅️ Esquerda | Gira / curva à esquerda |
| ➡️ Direita | Gira / curva à direita |
| 🔺 Triângulo | Garfo sobe **devagar** |
| ⭕ Bolinha | Garfo sobe **rápido** |
| ❌ X | Garfo desce **devagar** |
| ⬜ Quadrado | Garfo desce **rápido** |
| ▶️ START | Rearmar após emergência |

Nome do Bluetooth: **fatal_automation**

---

## 6. Como a máquina se comporta

| Situação | LED Verde | LEDs Amarelos | Buzzer |
|----------|:---------:|---------------|--------|
| Desligada (aguardando cartão) | Apagado | Radar | Radar |
| Ligada | **Aceso** | Radar | Radar |
| Cartão autorizado (liga) | — | — | 2 bipes agudos |
| Cartão autorizado (desliga) | — | — | 1 bipe |
| Cartão **não** autorizado | — | — | 3 bipes graves |
| Obstáculo 25–40 cm | — | Direito aceso | Bipe lento |
| Obstáculo 15–25 cm | — | Ambos acesos | Bipe médio |
| Obstáculo < 15 cm | — | Ambos piscando | Bipe rápido + **bloqueia avanço** |
| 🚨 **Emergência** | Apagado | Alternando | Alarme contínuo |

**Rearmar após emergência:** soltar o botão → apertar **START** no Dabble → passar o cartão autorizado.

---

## 7. ✅ Checklist final antes de ligar

- [ ] Todos os **GNDs** estão interligados
- [ ] **RFID** está no **3V3** (não no 5V)
- [ ] **HC-SR04 ECHO** passa pelo divisor de tensão (1 kΩ + 2 kΩ)
- [ ] Fins de curso e botão de emergência têm **resistor de 10 kΩ para GND**
- [ ] Jumpers **ENA** e **ENB** do L298N estão colocados
- [ ] Todos os LEDs têm resistor de **220 Ω**
- [ ] Buzzer é **passivo**
- [ ] Servo com capacitor (ou fonte separada) se o ESP32 reiniciar
- [ ] Arquivo `secrets.h` criado com `WIFI_SSID`, `WIFI_PASSWORD`, `API_URL` e `CONDUTOR`
- [ ] Biblioteca **MFRC522** instalada na Arduino IDE
- [ ] UIDs dos cartões cadastrados em `CARTOES[]` no código

---

## 8. 🧪 Ordem sugerida de testes

1. **Só o ESP32** → abrir o Serial Monitor (115200) e ver se inicia sem erro.
2. **RFID** → aproximar o cartão e anotar o UID no Serial Monitor.
3. **LEDs e buzzer** → passar o cartão e ver o LED verde acender + 2 bipes.
4. **HC-SR04** → aproximar a mão e ver os LEDs amarelos e o buzzer reagirem.
5. **DHT22** → conferir temperatura/umidade no Serial Monitor.
6. **Botão de emergência** → apertar e ver o alarme; rearmar com START.
7. **Servo + fins de curso** → mover o garfo e passar o ímã nos reeds.
8. **Motores** → testar **sem carga** e com a empilhadeira levantada, depois no chão.
9. **API** → conferir o POST a cada 15 s no Serial Monitor.

---

## 9. 🛠️ Problemas comuns

| Sintoma | Causa provável | Solução |
|---------|----------------|---------|
| ESP32 não sobe / não aceita upload | IN4 no GPIO 12 | Desconectar IN4 durante o upload |
| ESP32 reinicia quando o servo move | Falta de corrente | Capacitor 470 µF ou fonte separada p/ servo |
| Motor gira ao contrário | Fios invertidos | Trocar OUT1↔OUT2 ou OUT3↔OUT4 |
| Fim de curso / emergência sempre ativo | Pino flutuando ou lógica invertida | Conferir o resistor de 10 kΩ ou trocar `NIVEL_ATIVO` para `LOW` |
| RFID não lê | Fiação SPI ou alimentação | Conferir 3V3 e pinos 5, 13, 18, 19, 23 |
| Distância sempre 9999 | TRIG/ECHO trocados ou sem 5V | Conferir ligação e alimentação do HC-SR04 |
| Buzzer só faz um tom | Buzzer ativo | Trocar por buzzer **passivo** |
| Servo gira ao contrário dos fins de curso | Sentido do servo | Trocar os reeds superior ↔ inferior |

---

## 10. 📚 Bibliotecas e configuração da Arduino IDE

### 10.1 Placa ESP32

1. Abra **Arquivo → Preferências**.
2. Em **URLs Adicionais para Gerenciadores de Placas**, adicione:
   ```
   https://espressif.github.io/arduino-esp32/package_esp32_index.json
   ```
3. Abra **Ferramentas → Placa → Gerenciador de Placas**, procure **esp32** e instale o pacote **"esp32 by Espressif Systems"**.
4. Selecione a placa: **Ferramentas → Placa → ESP32 Arduino → ESP32 Dev Module** (ou *DOIT ESP32 DEVKIT V1*).

### 10.2 Bibliotecas a instalar

Abra **Sketch → Incluir Biblioteca → Gerenciar Bibliotecas** (ou `Ctrl + Shift + I`) e instale:

| # | Biblioteca (nome para pesquisar) | Autor | Usada para |
|:-:|----------------------------------|-------|------------|
| 1 | **DabbleESP32** | STEMpedia | Controle por Bluetooth (Gamepad) |
| 2 | **DHT sensor library** | Adafruit | Sensor DHT22 |
| 3 | **Adafruit Unified Sensor** | Adafruit | Dependência obrigatória do DHT |
| 4 | **ESP32Servo** | Kevin Harrington, John K. Bennett | Servo SG90 (garfo) |
| 5 | **MFRC522** | GithubCommunity (Miguel Balboa) | Leitor RFID RC522 |

> 💡 Ao instalar a **DHT sensor library**, a IDE pergunta se quer instalar as dependências. Clique em **"Instalar tudo"** para já trazer a *Adafruit Unified Sensor*.

### 10.3 Bibliotecas que já vêm com o pacote ESP32 (não precisa instalar)

| Biblioteca | Usada para |
|------------|------------|
| `WiFi.h` | Conexão Wi-Fi |
| `HTTPClient.h` | Envio dos dados para a API (POST) |
| `SPI.h` | Comunicação com o RFID |

### 10.4 Arquivo `secrets.h`

Crie um arquivo chamado **`secrets.h`** na **mesma pasta** do `fatal_automation.ino`:

```cpp
#define WIFI_SSID     "nome_da_sua_rede"
#define WIFI_PASSWORD "senha_da_rede"
#define API_URL       "http://IP_DO_SERVIDOR:PORTA/rota"
#define CONDUTOR      "Condutor Padrao"
```

> ⚠️ O ESP32 só conecta em redes **2,4 GHz**. Rede 5 GHz não funciona.

### 10.5 Ajuste recomendado na IDE

Wi-Fi + Bluetooth juntos ocupam bastante memória. Se aparecer o erro **"Sketch too big"** ou **"text section exceeds available space"**, vá em:

**Ferramentas → Partition Scheme → Huge APP (3MB No OTA/1MB SPIFFS)**

### 10.6 Se der erro na hora de compilar

| Erro | Solução |
|------|---------|
| `DabbleESP32.h: No such file` | Instalar a biblioteca **DabbleESP32** |
| `DHT.h: No such file` | Instalar **DHT sensor library** |
| `Adafruit_Sensor.h: No such file` | Instalar **Adafruit Unified Sensor** |
| `ESP32Servo.h: No such file` | Instalar **ESP32Servo** |
| `MFRC522.h: No such file` | Instalar **MFRC522** (autor GithubCommunity) |
| `secrets.h: No such file` | Criar o `secrets.h` na mesma pasta do `.ino` |
| Erros estranhos em `tone()` / `ledc` | Tentar o pacote **esp32 (Espressif) versão 2.0.x** em *Gerenciador de Placas* |
| Pasta do sketch com nome diferente | A pasta deve se chamar **`fatal_automation`**, igual ao `.ino` |
