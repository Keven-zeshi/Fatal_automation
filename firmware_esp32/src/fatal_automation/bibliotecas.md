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
