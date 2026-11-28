
/*
  Projeto: Deteccao Automatica de Quedas com ESP32
  Componentes: ESP32, MPU6050 e buzzer piezoeletrico
  Comunicacao: Wi-Fi + MQTT -> Node-RED
  Prototipo educacional: limiares experimentais, nao e dispositivo medico.
*/

#include <Wire.h>
#include <WiFi.h>
#include <PubSubClient.h>
#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>
#include <math.h>

const int PINO_SDA = 21;
const int PINO_SCL = 22;
const int PINO_BUZZER = 25;

// No Wokwi, usamos a rede Wi-Fi virtual. Na placa fisica,
// substitua estes valores pelas credenciais da sua rede.
const char* WIFI_NOME = "Wokwi-GUEST";
const char* WIFI_SENHA = "";

// Broker publico SOMENTE para demonstracoes, sem dados pessoais.
const char* MQTT_SERVIDOR = "broker.emqx.io";
const int MQTT_PORTA = 1883;
const char* MQTT_TOPICO = "mackenzie/iot/queda/prototipo-01/alerta";
const char* MQTT_TOPICO_STATUS = "mackenzie/iot/queda/prototipo-01/status";

// Valores iniciais para os testes; devem ser calibrados com experimentos.
const float LIMIAR_QUASE_QUEDA_LIVRE_G = 0.55;
const float LIMIAR_IMPACTO_G = 2.20;
const float TOLERANCIA_REPOUSO_G = 0.30;
const float LIMIAR_GIRO_REPOUSO_RAD_S = 0.80;
const unsigned long JANELA_IMPACTO_MS = 30000;
const unsigned long JANELA_REPOUSO_MS = 30000;
const unsigned long REPOUSO_MINIMO_MS = 700;
const unsigned long INTERVALO_ENTRE_ALERTAS_MS = 3500;
const unsigned long TEMPO_BUZZER_MS = 1500;
const unsigned long INTERVALO_STATUS_MS = 15000;

Adafruit_MPU6050 mpu;
WiFiClient clienteWifi;
PubSubClient mqtt(clienteWifi);

enum Etapa {
  MONITORANDO,
  ESPERANDO_IMPACTO,
  CONFIRMANDO_REPOUSO,
  PAUSA_APOS_ALERTA
};

Etapa etapa = MONITORANDO;

unsigned long inicioEtapa = 0;
unsigned long inicioRepouso = 0;
unsigned long ultimoLog = 0;
unsigned long ultimaTentativaWifi = 0;
unsigned long ultimaTentativaMqtt = 0;
unsigned long inicioSom = 0;
unsigned long ultimoStatus = 0;

bool somAtivo = false;
bool mensagemPendente = false;

float ultimoImpactoG = 0.0;
char mensagem[180];

void enviarMensagemPendente() {
  if (!mensagemPendente || !mqtt.connected()) return;

  if (mqtt.publish(MQTT_TOPICO, mensagem)) {
    Serial.println("[MQTT] Alerta enviado ao broker.");
    mensagemPendente = false;
  }
}

void cuidarDasConexoes(unsigned long agora) {
  if (WiFi.status() != WL_CONNECTED) {
    if (agora - ultimaTentativaWifi >= 10000) {
      ultimaTentativaWifi = agora;

      Serial.println("[Wi-Fi] Tentando reconectar...");
      WiFi.begin(WIFI_NOME, WIFI_SENHA, 6);
    }

    return;
  }

  if (!mqtt.connected()) {
    if (agora - ultimaTentativaMqtt >= 5000) {
      ultimaTentativaMqtt = agora;

      String id = "detector-quedas-" +
                  String((uint32_t)ESP.getEfuseMac(), HEX);

      Serial.println("[MQTT] Tentando conectar...");

      if (mqtt.connect(id.c_str())) {
        Serial.println("[MQTT] Conectado ao broker remoto EMQX.");

        mqtt.publish(
          MQTT_TOPICO_STATUS,
          "{\"dispositivo\":\"esp32\",\"status\":\"online\"}"
        );

        ultimoStatus = agora;

      } else {
        // Diagnostico: informa o codigo de erro da conexao MQTT.
        Serial.printf(
          "[MQTT] Falha na conexao. Codigo: %d\n",
          mqtt.state()
        );
      }
    }

    return;
  }

  mqtt.loop();

  if (agora - ultimoStatus >= INTERVALO_STATUS_MS) {
    ultimoStatus = agora;

    if (mqtt.publish(
      MQTT_TOPICO_STATUS,
      "{\"dispositivo\":\"esp32\",\"status\":\"online\"}"
    )) {
      Serial.println("[MQTT] Status enviado ao broker remoto.");
    }
  }

  enviarMensagemPendente();
}

void ativarAlerta(unsigned long agora) {
  Serial.println("*** POSSIVEL QUEDA IDENTIFICADA ***");

  tone(PINO_BUZZER, 1200);

  somAtivo = true;
  inicioSom = agora;

  snprintf(
    mensagem,
    sizeof(mensagem),
    "{\"evento\":\"possivel_queda\",\"impacto_g\":%.2f,\"tempo_ms\":%lu}",
    ultimoImpactoG,
    agora
  );

  mensagemPendente = true;
  enviarMensagemPendente();

  etapa = PAUSA_APOS_ALERTA;
  inicioEtapa = agora;
}

void atualizarBuzzer(unsigned long agora) {
  if (somAtivo && agora - inicioSom >= TEMPO_BUZZER_MS) {
    noTone(PINO_BUZZER);
    somAtivo = false;
  }
}

void setup() {
  Serial.begin(115200);

  pinMode(PINO_BUZZER, OUTPUT);

  Wire.begin(PINO_SDA, PINO_SCL);

  if (!mpu.begin()) {
    Serial.println(
      "[ERRO] MPU6050 nao encontrado. Confira SDA, SCL, VCC e GND."
    );

    while (true) {
      delay(500);
    }
  }

  mpu.setAccelerometerRange(MPU6050_RANGE_8_G);
  mpu.setGyroRange(MPU6050_RANGE_500_DEG);
  mpu.setFilterBandwidth(MPU6050_BAND_21_HZ);

  Serial.println("[OK] MPU6050 conectado.");

  mqtt.setServer(MQTT_SERVIDOR, MQTT_PORTA);

  WiFi.begin(WIFI_NOME, WIFI_SENHA, 6);

  ultimaTentativaWifi = millis();

  Serial.println("[Wi-Fi] Iniciando conexao...");
}

void loop() {
  const unsigned long agora = millis();

  cuidarDasConexoes(agora);
  atualizarBuzzer(agora);

  sensors_event_t aceleracao, giroscopio, temperatura;

  mpu.getEvent(
    &aceleracao,
    &giroscopio,
    &temperatura
  );

  // O MPU6050 informa aceleracao em m/s2 e velocidade angular em rad/s.
  const float moduloA = sqrtf(
    aceleracao.acceleration.x * aceleracao.acceleration.x +
    aceleracao.acceleration.y * aceleracao.acceleration.y +
    aceleracao.acceleration.z * aceleracao.acceleration.z
  );

  const float aceleracaoG = moduloA / 9.80665f;

  const float moduloGiro = sqrtf(
    giroscopio.gyro.x * giroscopio.gyro.x +
    giroscopio.gyro.y * giroscopio.gyro.y +
    giroscopio.gyro.z * giroscopio.gyro.z
  );

  if (agora - ultimoLog >= 500) {
    ultimoLog = agora;

    Serial.printf(
      "Aceleracao: %.2f g | Rotacao: %.2f rad/s | Etapa: %d\n",
      aceleracaoG,
      moduloGiro,
      (int)etapa
    );
  }

  switch (etapa) {

    case MONITORANDO:
      if (aceleracaoG < LIMIAR_QUASE_QUEDA_LIVRE_G) {
        etapa = ESPERANDO_IMPACTO;
        inicioEtapa = agora;

        Serial.println(
          "[Sensor] Baixa aceleracao: aguardando impacto."
        );
      }
      break;

    case ESPERANDO_IMPACTO:
      if (aceleracaoG > LIMIAR_IMPACTO_G) {
        ultimoImpactoG = aceleracaoG;

        etapa = CONFIRMANDO_REPOUSO;
        inicioEtapa = agora;
        inicioRepouso = 0;

        Serial.println(
          "[Sensor] Impacto identificado: conferindo repouso."
        );

      } else if (agora - inicioEtapa > JANELA_IMPACTO_MS) {
        etapa = MONITORANDO;
      }
      break;

    case CONFIRMANDO_REPOUSO: {
      bool emRepouso =
        fabsf(aceleracaoG - 1.0f) < TOLERANCIA_REPOUSO_G &&
        moduloGiro < LIMIAR_GIRO_REPOUSO_RAD_S;

      if (emRepouso) {
        if (inicioRepouso == 0) {
          inicioRepouso = agora;
        }

        if (agora - inicioRepouso >= REPOUSO_MINIMO_MS) {
          ativarAlerta(agora);
        }

      } else {
        inicioRepouso = 0;
      }

      if (
        etapa == CONFIRMANDO_REPOUSO &&
        agora - inicioEtapa > JANELA_REPOUSO_MS
      ) {
        etapa = MONITORANDO;

        Serial.println(
          "[Sensor] Nao houve repouso: evento descartado."
        );
      }

      break;
    }

    case PAUSA_APOS_ALERTA:
      if (agora - inicioEtapa >= INTERVALO_ENTRE_ALERTAS_MS) {
        etapa = MONITORANDO;

        Serial.println("[Sensor] Monitoramento retomado.");
      }
      break;
  }

  delay(50);
}
