-- Schema de referencia. O db_init.py cria exatamente isto automaticamente.
CREATE DATABASE IF NOT EXISTS empilhadeira_iot
  CHARACTER SET utf8mb4 COLLATE utf8mb4_unicode_ci;

USE empilhadeira_iot;

CREATE TABLE IF NOT EXISTS leituras (
  id            BIGINT UNSIGNED NOT NULL AUTO_INCREMENT,
  condutor      VARCHAR(50)  NOT NULL,
  temperatura   DECIMAL(5,2) NULL COMMENT 'graus Celsius (DHT22)',
  umidade       DECIMAL(5,2) NULL COMMENT 'percentual (DHT22)',
  distancia_cm  INT          NULL COMMENT 'NULL = sem eco / fora de alcance',
  criado_em     TIMESTAMP    NOT NULL DEFAULT CURRENT_TIMESTAMP,
  PRIMARY KEY (id),
  INDEX idx_leituras_criado_em (criado_em),
  INDEX idx_leituras_condutor (condutor)
) ENGINE=InnoDB;

-- Consultas uteis para conferir:
-- SELECT * FROM leituras ORDER BY id DESC LIMIT 5;
-- SELECT condutor, COUNT(*), AVG(temperatura) FROM leituras GROUP BY condutor;
