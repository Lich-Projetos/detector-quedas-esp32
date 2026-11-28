# Detector de possíveis quedas com ESP32

Projeto desenvolvido no Wokwi com ESP32 DevKitC, sensor MPU6050, buzzer piezoelétrico e comunicação MQTT.

O ESP32 lê os dados de aceleração e rotação do MPU6050. O programa verifica uma sequência de baixa aceleração, impacto e repouso. Quando as condições são atendidas, o buzzer é acionado e uma mensagem de alerta é publicada no broker MQTT.

**Projeto no Wokwi:** https://wokwi.com/projects/478697477338153985

## Hardware

| Componente | Ligação |
|---|---|
| ESP32 DevKitC | Controlador do protótipo |
| MPU6050 - VCC | 3V3 |
| MPU6050 - GND | GND |
| MPU6050 - SDA | GPIO 21 |
| MPU6050 - SCL | GPIO 22 |
| Buzzer - positivo | GPIO 25 |
| Buzzer - negativo | GND |

## Ambiente de desenvolvimento

- IDE: Visual Studio Code com PlatformIO IDE.
- Plataforma: ESP32 / Arduino.
- Linguagem: C++.
- Monitor serial: 115200 baud.

As bibliotecas utilizadas estão listadas em `libraries.txt` e em `platformio.ini`.

## Comunicação MQTT

A simulação utiliza a rede Wi-Fi `Wokwi-GUEST` e o broker público EMQX.

- Broker: `broker.emqx.io`
- Porta: `1883`
- Transporte: MQTT sobre TCP
- Tópico de status: `mackenzie/iot/queda/prototipo-01/status`
- Tópico de alerta: `mackenzie/iot/queda/prototipo-01/alerta`

O fluxo em `node-red/flow.json` recebe os dois tópicos e mostra as mensagens nos nós Debug do Node-RED.

## Lógica de detecção

O firmware utiliza os seguintes parâmetros experimentais:

- Baixa aceleração: abaixo de 0,55 g.
- Impacto: acima de 2,20 g.
- Repouso: aceleração próxima de 1 g, com tolerância de 0,30 g.
- Rotação no repouso: abaixo de 0,80 rad/s.
- Tempo mínimo de repouso: 700 ms.
- Janelas de espera para impacto e repouso: 30 segundos.
- Buzzer: tom de 1.200 Hz durante 1,5 segundo.

A mensagem de alerta contém o evento, o valor de impacto e o tempo decorrido desde o início da simulação (`tempo_ms`).

## Arquivos

- `src/main.cpp`: firmware da ESP32.
- `platformio.ini`: configuração de compilação do PlatformIO.
- `libraries.txt`: bibliotecas do Wokwi.
- `diagram.json`: ligações entre ESP32, MPU6050 e buzzer.
- `wokwi.toml`: configuração do Wokwi CLI.
- `node-red/flow.json`: fluxo para receber status e alertas MQTT.
- `automacao/`: cenários de funcionamento normal, queda completa e impacto sem repouso.
- `resultados/testes_funcionais.csv`: valores de impacto e resultados das quatro simulações.
- `node-red/README.md`: instruções para importar o fluxo no Node-RED.

## Compilação

1. Abra a pasta do projeto no Visual Studio Code com a extensão PlatformIO IDE instalada.
2. No terminal, execute:

   `pio run`

3. Para acompanhar as mensagens seriais, utilize 115200 baud.

Os cenários YAML da pasta `automacao` podem ser executados com o Wokwi CLI, a partir da pasta do projeto.

## Observação

O projeto foi desenvolvido e testado em ambiente simulado. Os limiares são parâmetros experimentais e não representam validação clínica ou uso como dispositivo médico. O broker indicado é público e utiliza conexão sem TLS; não envie dados pessoais por esses tópicos.


## Vídeo de demonstração

https://youtu.be/L-WPr57OLAE

## Documentação

A descrição do funcionamento, ligações, lógica do firmware, comunicação MQTT e resultados dos testes está em `documentacao/funcionamento.md`.
