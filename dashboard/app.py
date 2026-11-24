"""Dashboard (Streamlit): faz pull periodico no MySQL e mostra as leituras.

Uso (dentro de dashboard/):
    streamlit run app.py
"""
import os
from pathlib import Path

import mysql.connector
import pandas as pd
import streamlit as st
from dotenv import load_dotenv

load_dotenv(Path(__file__).resolve().parent.parent / ".env")

DB = dict(
    host=os.getenv("DB_HOST", "127.0.0.1"),
    port=int(os.getenv("DB_PORT", "3306")),
    user=os.getenv("DB_USER", "empilhadeira"),
    password=os.getenv("DB_PASSWORD", ""),
    database=os.getenv("DB_NAME", "empilhadeira_iot"),
    connection_timeout=5,
)
REFRESH = int(os.getenv("DASH_REFRESH_SECONDS", "2"))
MAX_ROWS = int(os.getenv("DASH_MAX_ROWS", "200"))

st.set_page_config(page_title="Empilhadeira IoT", page_icon="🏗️", layout="wide")
st.title("🏗️ Empilhadeira IoT - Telemetria")


def buscar(condutor: str | None) -> pd.DataFrame:
    conn = mysql.connector.connect(**DB)
    try:
        sql = ("SELECT id, condutor, temperatura, umidade, distancia_cm, criado_em "
               "FROM leituras ")
        params: list = []
        if condutor:
            sql += "WHERE condutor = %s "
            params.append(condutor)
        sql += "ORDER BY id DESC LIMIT %s"
        params.append(MAX_ROWS)
        cur = conn.cursor(dictionary=True)
        cur.execute(sql, params)
        rows = cur.fetchall()
        cur.close()
    finally:
        conn.close()
    df = pd.DataFrame(rows)
    for col in ("temperatura", "umidade"):
        if col in df:
            df[col] = df[col].astype(float)
    return df


def condutores() -> list[str]:
    conn = mysql.connector.connect(**DB)
    cur = conn.cursor()
    cur.execute("SELECT DISTINCT condutor FROM leituras ORDER BY condutor")
    nomes = [r[0] for r in cur.fetchall()]
    cur.close()
    conn.close()
    return nomes


try:
    opcoes = ["Todos"] + condutores()
except mysql.connector.Error as e:
    st.error(f"Nao consegui conectar ao MySQL ({DB['host']}:{DB['port']}): {e}")
    st.stop()

escolha = st.sidebar.selectbox("Condutor", opcoes)
st.sidebar.caption(f"Atualiza a cada {REFRESH}s - ultimas {MAX_ROWS} leituras")
st.sidebar.caption(f"Banco: {DB['host']}:{DB['port']}/{DB['database']}")


@st.fragment(run_every=REFRESH)
def painel() -> None:
    try:
        df = buscar(None if escolha == "Todos" else escolha)
    except mysql.connector.Error as e:
        st.error(f"Erro ao consultar o banco: {e}")
        return
    if df.empty:
        st.info("Nenhuma leitura ainda. Ligue o ESP32 ou rode simular_esp32.py.")
        return

    ult = df.iloc[0]
    c1, c2, c3, c4 = st.columns(4)
    c1.metric("Temperatura", f"{ult['temperatura']:.1f} °C")
    c2.metric("Umidade", f"{ult['umidade']:.1f} %")
    dist = ult["distancia_cm"]
    c3.metric("Distancia", "sem eco" if pd.isna(dist) else f"{int(dist)} cm")
    c4.metric("Ultima leitura", str(ult["criado_em"]))

    if not pd.isna(dist) and dist < 15:
        st.warning("⚠️ Obstaculo muito proximo (< 15 cm)!")

    graf = df.sort_values("id").set_index("criado_em")
    g1, g2 = st.columns(2)
    g1.subheader("Temperatura e umidade")
    g1.line_chart(graf[["temperatura", "umidade"]])
    g2.subheader("Distancia (cm)")
    g2.line_chart(graf[["distancia_cm"]])

    st.subheader("Ultimas leituras")
    st.dataframe(df, use_container_width=True, hide_index=True)


painel()
