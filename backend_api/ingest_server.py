"""Receptor HTTP: recebe o POST do ESP32, valida e grava no MySQL.

Uso (dentro de backend_api/):
    python ingest_server.py
Docs interativas: http://localhost:8000/docs
"""
import logging
from typing import Optional

import mysql.connector
import uvicorn
from fastapi import FastAPI, HTTPException
from pydantic import BaseModel, Field

import config
from db_init import init_db

logging.basicConfig(level=logging.INFO, format="%(asctime)s %(levelname)s %(message)s")
log = logging.getLogger("ingest")

app = FastAPI(title="Empilhadeira IoT - Ingestao")

DIST_SEM_ECO = 9999  # valor que o firmware manda quando o ultrassonico nao recebe eco


class Telemetria(BaseModel):
    condutor: str = Field(min_length=1, max_length=50)
    temp: float = Field(ge=-40, le=80)    # faixa do DHT22
    umid: float = Field(ge=0, le=100)
    dist: int = Field(ge=0)


def conectar():
    return mysql.connector.connect(
        host=config.DB_HOST,
        port=config.DB_PORT,
        user=config.DB_USER,
        password=config.DB_PASSWORD,
        database=config.DB_NAME,
        connection_timeout=5,
    )


@app.on_event("startup")
def _startup() -> None:
    # Garante banco/tabela ao subir, mesmo em PC novo
    init_db()


@app.get("/health")
def health():
    try:
        conn = conectar()
        conn.close()
        return {"api": "ok", "mysql": "ok"}
    except mysql.connector.Error as e:
        raise HTTPException(status_code=503, detail=f"mysql indisponivel: {e}")


@app.post("/telemetry", status_code=201)
def receber(t: Telemetria):
    distancia: Optional[int] = None if t.dist >= DIST_SEM_ECO else t.dist
    try:
        conn = conectar()
        cur = conn.cursor()
        cur.execute(
            "INSERT INTO leituras (condutor, temperatura, umidade, distancia_cm) "
            "VALUES (%s, %s, %s, %s)",
            (t.condutor, t.temp, t.umid, distancia),
        )
        conn.commit()
        novo_id = cur.lastrowid
        cur.close()
        conn.close()
    except mysql.connector.Error as e:
        log.error("Falha no INSERT: %s", e)
        raise HTTPException(status_code=500, detail="erro ao gravar no banco")
    log.info("Gravado id=%s %s temp=%.1f umid=%.1f dist=%s",
             novo_id, t.condutor, t.temp, t.umid, distancia)
    return {"status": "ok", "id": novo_id}


if __name__ == "__main__":
    uvicorn.run(app, host=config.API_HOST, port=config.API_PORT)
