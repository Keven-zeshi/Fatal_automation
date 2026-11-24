"""Simula o ESP32: manda leituras falsas para a API (testa tudo sem hardware).

Uso:  python simular_esp32.py [URL] [quantidade]
Ex.:  python simular_esp32.py http://127.0.0.1:8000/telemetry 10
"""
import json
import random
import sys
import time
import urllib.request

url = sys.argv[1] if len(sys.argv) > 1 else "http://127.0.0.1:8000/telemetry"
qtd = int(sys.argv[2]) if len(sys.argv) > 2 else 5

for i in range(qtd):
    corpo = {
        "condutor": "Teste",
        "temp": round(random.uniform(22, 32), 2),
        "umid": round(random.uniform(40, 80), 2),
        "dist": random.choice([8, 15, 22, 35, 60, 9999]),
    }
    req = urllib.request.Request(
        url, data=json.dumps(corpo).encode(), headers={"Content-Type": "application/json"}
    )
    with urllib.request.urlopen(req, timeout=5) as r:
        print(i + 1, r.status, r.read().decode())
    time.sleep(1)
