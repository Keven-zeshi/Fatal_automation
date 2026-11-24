"""Cria banco, usuario e tabela se nao existirem (idempotente).

Pode rodar quantas vezes quiser: nunca apaga dados.
Uso:  python db_init.py
"""
import mysql.connector

import config

SQL_TABELA = """
CREATE TABLE IF NOT EXISTS leituras (
  id            BIGINT UNSIGNED NOT NULL AUTO_INCREMENT,
  condutor      VARCHAR(50)  NOT NULL,
  temperatura   DECIMAL(5,2) NULL,
  umidade       DECIMAL(5,2) NULL,
  distancia_cm  INT          NULL,
  criado_em     TIMESTAMP    NOT NULL DEFAULT CURRENT_TIMESTAMP,
  PRIMARY KEY (id),
  INDEX idx_leituras_criado_em (criado_em),
  INDEX idx_leituras_condutor (condutor)
) ENGINE=InnoDB
"""


def init_db(verbose: bool = True) -> None:
    # 1) Conecta SEM escolher banco (ele pode nao existir ainda)
    admin = mysql.connector.connect(
        host=config.DB_HOST,
        port=config.DB_PORT,
        user=config.DB_ADMIN_USER,
        password=config.DB_ADMIN_PASSWORD,
    )
    cur = admin.cursor()
    cur.execute(
        f"CREATE DATABASE IF NOT EXISTS `{config.DB_NAME}` "
        "CHARACTER SET utf8mb4 COLLATE utf8mb4_unicode_ci"
    )

    # 2) Cria o usuario da aplicacao (so se o admin for diferente dele)
    if config.DB_ADMIN_USER != config.DB_USER:
        cur.execute(
            "CREATE USER IF NOT EXISTS %s@'%%' IDENTIFIED BY %s",
            (config.DB_USER, config.DB_PASSWORD),
        )
        cur.execute(
            f"GRANT ALL PRIVILEGES ON `{config.DB_NAME}`.* TO %s@'%%'",
            (config.DB_USER,),
        )
        cur.execute("FLUSH PRIVILEGES")
    admin.commit()

    # 3) Cria a tabela dentro do banco
    cur.execute(f"USE `{config.DB_NAME}`")
    cur.execute(SQL_TABELA)
    admin.commit()
    cur.close()
    admin.close()
    if verbose:
        print(f"[db_init] OK: banco '{config.DB_NAME}' e tabela 'leituras' prontos "
              f"em {config.DB_HOST}:{config.DB_PORT}")


if __name__ == "__main__":
    init_db()
