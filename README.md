# 🏗️ Empilhadeira IoT — ESP32 + API Python + MySQL + Dashboard

Projeto de uma empilhadeira em miniatura controlada por Bluetooth (app Dabble) que mede
temperatura/umidade (DHT22) e distância (ultrassônico) e **envia as leituras para um banco MySQL**.
Um dashboard lê o banco e mostra tudo quase em tempo real.

## Arquitetura

```
ESP32  --HTTP POST (JSON)-->  API Python (FastAPI)  --INSERT-->  MySQL  <--SELECT--  Dashboard (Streamlit)
```

- O **ESP32 não fala direto com o MySQL**: ele só faz um POST para a API. Assim a senha do banco
  fica fora do firmware e os dados são validados antes de gravar.
- **API e Dashboard leem o mesmo `.env`**: trocar de PC = editar um arquivo só.

## Estrutura

```
PASTA_PROJETO/
├── firmware_esp32/     # Código do ESP32 (PlatformIO / Arduino)
│   ├── platformio.ini
│   └── src/
│       ├── main.cpp
│       └── secrets.h.example   # copie para secrets.h (Wi-Fi + IP da API)
├── backend_api/        # API receptora + criação automática do banco
│   ├── config.py           # lê o .env
│   ├── db_init.py          # cria banco/usuário/tabela (IF NOT EXISTS)
│   ├── ingest_server.py    # POST /telemetry -> INSERT no MySQL
│   ├── simular_esp32.py    # manda leituras falsas (teste sem hardware)
│   └── requirements.txt
├── dashboard/          # Interface (Streamlit) que consulta o MySQL
│   ├── app.py
│   └── requirements.txt
├── sql/schema.sql      # Schema de referência (o db_init.py já cria tudo)
├── .env.example        # Variáveis de ambiente (copie para .env)
└── .gitignore
```

## Pré-requisitos

- Python 3.10+
- MySQL Server instalado e rodando (no PC que será o "servidor")
- PlatformIO (VS Code) para gravar o ESP32

## Como rodar

### 1. Configurar o `.env`

```bash
cp .env.example .env      # Windows: copy .env.example .env
```

Edite `DB_PASSWORD` e, se for usar o usuário `root` para criar o banco, `DB_ADMIN_PASSWORD`.
Se API, dashboard e MySQL rodam no **mesmo PC**, deixe `DB_HOST=127.0.0.1`.

### 2. Subir a API (Terminal 1)

```bash
cd backend_api
python -m venv .venv
.venv\Scripts\activate          # Linux/Mac: source .venv/bin/activate
pip install -r requirements.txt
python ingest_server.py
```

Ao iniciar, a API **cria o banco, o usuário e a tabela sozinha** (`db_init.py`). Também dá para
rodar só `python db_init.py`. Teste: abra `http://localhost:8000/health` (deve mostrar `mysql: ok`).

### 3. Testar sem o ESP32 (opcional)

```bash
python simular_esp32.py http://127.0.0.1:8000/telemetry 10
```

### 4. Subir o Dashboard (Terminal 2)

```bash
cd dashboard
python -m venv .venv
.venv\Scripts\activate
pip install -r requirements.txt
streamlit run app.py
```

Abre em `http://localhost:8501` e atualiza sozinho a cada `DASH_REFRESH_SECONDS`.

### 5. Gravar o ESP32

```bash
cd firmware_esp32/src
cp secrets.h.example secrets.h
```

Edite `secrets.h` com o Wi-Fi e o **IP do PC que roda a API** (`ipconfig` no Windows, `ip addr` no Linux),
por exemplo `http://192.168.1.50:8000/telemetry`. Depois compile e grave com o PlatformIO.
No Monitor Serial você deve ver `Resposta HTTP: 201`.

## Trocando de PC (laboratório da escola)

| O que mudou | O que fazer |
|---|---|
| PC onde rodam API + MySQL + dashboard (tudo junto) | Instale o MySQL, copie o projeto, crie o `.env`, rode a API. **O ESP32 só precisa ser regravado se o IP do PC mudou.** |
| Dashboard em outro PC que o do banco | No `.env` do dashboard, `DB_HOST=<IP do PC do banco>` e libere acesso remoto no MySQL (`bind-address`, usuário `@'%'`, porta 3306) |

Para **não regravar o ESP32**, reserve um IP fixo para o PC no roteador/hotspot.

> ⚠️ Cada MySQL guarda seus próprios dados: trocar o `DB_HOST` não leva os dados antigos junto.

## Problemas comuns

- **ESP32 não chega na API:** firewall do Windows bloqueando a porta 8000 (libere), ESP32 e PC em redes
  diferentes, ou rede da escola com isolamento de clientes (AP isolation). Um hotspot de celular costuma resolver.
- **`Falha no HTTP POST` no Serial:** IP errado em `secrets.h` ou API desligada.
- **Dashboard mostra erro de conexão:** confira `.env` e se o serviço do MySQL está ativo.
- **Radar "engasga" a cada 15 s:** o POST bloqueia o `loop()` por instantes (timeout de 2 s se a API estiver fora).

## Pinagem

| Componente | GPIO |
|---|---|
| Ultrassônico TRIG / ECHO | 16 / 17 |
| Buzzer | 18 |
| LED verde / amarelo 1 / amarelo 2 | 2 / 13 / 15 |
| Servo | 22 |
| DHT22 | 21 |

## Controles (Dabble Gamepad)

▲ sobe devagar · ● sobe rápido · ✕ desce devagar · ■ desce rápido
