"""Configuracao compartilhada: le o .env da RAIZ do projeto.

Tanto a API quanto o dashboard leem o MESMO .env, entao trocar de PC
e editar um arquivo so.
"""
import os
from pathlib import Path

from dotenv import load_dotenv

RAIZ = Path(__file__).resolve().parent.parent
load_dotenv(RAIZ / ".env")


def env(nome: str, padrao: str = "") -> str:
    return os.getenv(nome, padrao)


DB_HOST = env("DB_HOST", "127.0.0.1")
DB_PORT = int(env("DB_PORT", "3306"))
DB_USER = env("DB_USER", "empilhadeira")
DB_PASSWORD = env("DB_PASSWORD", "")
DB_NAME = env("DB_NAME", "empilhadeira_iot")

# Admin so e usado para criar banco/usuario. Se vazio, usa o DB_USER.
DB_ADMIN_USER = env("DB_ADMIN_USER") or DB_USER
DB_ADMIN_PASSWORD = env("DB_ADMIN_PASSWORD") if env("DB_ADMIN_USER") else DB_PASSWORD

API_HOST = env("API_HOST", "0.0.0.0")
API_PORT = int(env("API_PORT", "8000"))
