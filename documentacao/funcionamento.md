# Documentação do projeto

## 1. Objetivo

O protótipo identifica uma sequência de movimentos que pode representar uma queda. Quando as condições definidas no firmware são atendidas, o ESP32 aciona um buzzer e publica uma mensagem MQTT para acompanhamento remoto.

O projeto está relacionado ao ODS 3 - Saúde e Bem-Estar. É uma demonstração acadêmica e não possui validação clínica.

## 2. Componentes e ligações

| Componente | Ligação / função |
|---|---|
| ESP32 DevKitC | Controlador do sistema |
| MPU6050 (módulo GY-521) | Acelerômetro e giroscópio de três eixos |
| MPU6050 VCC | 3V3 da ESP32 |
| MPU6050 GND | GND da ESP32 |
| MPU6050 SDA | GPIO 21 |
| MPU6050 SCL | GPIO 22 |
| Buzzer piezoelétrico (+) | GPIO 25 |
| Buzzer piezoelétrico (-) | GND |

Na simulação, as conexões são representadas no arquivo `diagram.json` e no projeto publicado no Wokwi. A implementação física não foi montada nesta etapa.

## 3. Ambiente de desenvolvimento

- IDE: Visual Studio Code com PlatformIO IDE.
- Framework: Arduino para ESP32.
- Linguagem: C++.
- Bibliotecas: Adafruit MPU6050, Adafruit Unified Sensor, Adafruit BusIO e PubSubClient.
- Monitor serial: 115200 baud.
- Simulador: Wokwi.

A configuração de compilação está em `platformio.ini`; a lista de bibliotecas do Wokwi está em `libraries.txt`.

## 4. Funcionamento do firmware

O ESP32 inicia a comunicação I2C e verifica o MPU6050. O programa lê os valores de aceleração nos eixos X, Y e Z e a velocidade angular do giroscópio. A aceleração total é calculada e convertida para g.

A sequência de detecção utiliza estes parâmetros:

- Baixa aceleração: abaixo de 0,55 g.
- Impacto: acima de 2,20 g.
- Repouso: aceleração próxima de 1 g, com tolerância de 0,30 g.
- Velocidade angular durante o repouso: abaixo de 0,80 rad/s.
- Repouso mínimo: 700 ms.
- Janela de espera para impacto e repouso: 30 segundos.
- Buzzer: 1.200 Hz por até 1,5 segundo.

A sequência é composta por baixa aceleração, impacto e confirmação de repouso. Um impacto sem repouso final é descartado. Quando o evento é confirmado, o buzzer é acionado e o ESP32 prepara a mensagem de alerta.

## 5. Comunicação Wi-Fi e MQTT

Na simulação, o ESP32 utiliza a rede Wi-Fi `Wokwi-GUEST`. A conexão MQTT é feita com o broker público EMQX:

- Servidor: `broker.emqx.io`
- Porta: `1883`
- Protocolo: MQTT sobre TCP/IP
- TLS: não utilizado nesta configuração.

Tópicos:

- Status: `mackenzie/iot/queda/prototipo-01/status`
- Alerta: `mackenzie/iot/queda/prototipo-01/alerta`

A mensagem de alerta é enviada em JSON, com os campos `evento`, `impacto_g` e `tempo_ms`. O campo `tempo_ms` corresponde ao tempo decorrido desde o início da simulação; não representa a latência de rede.

O fluxo `node-red/flow.json` possui nós MQTT IN para os tópicos de status e alerta, encaminhando as mensagens para nós Debug.

O broker é público e a conexão utiliza TCP sem TLS. Não publicar dados pessoais ou sensíveis nesses tópicos.

## 6. Como abrir e executar

1. Baixe ou clone este repositório.
2. Abra a pasta no Visual Studio Code com PlatformIO IDE.
3. Verifique as dependências em `platformio.ini`.
4. Compile pelo terminal com `pio run`.
5. Abra o projeto Wokwi indicado no README ou utilize os arquivos do circuito.
6. Para monitorar os dados, importe `node-red/flow.json` no Node-RED, confira os tópicos e clique em Deploy.
7. Acompanhe as mensagens no painel Debug.

## 7. Resultados das simulações

Foram realizadas quatro simulações completas no Wokwi. Nas quatro, o ESP32 reconheceu a sequência configurada, o buzzer soou e o alerta MQTT foi recebido no Node-RED.

| Teste | Impacto recebido no Node-RED |
|---|---:|
| 1 | 2,26 g |
| 2 | 2,28 g |
| 3 | 2,24 g |
| 4 | 2,83 g |
| Média | 2,40 g |

Os dados também estão no arquivo `resultados/testes_funcionais.csv`.

Os tempos de resposta mencionados no artigo são estimativas orientativas: 500 ms para o recebimento MQTT e 10 ms para o acionamento do buzzer. Não foram feitas medições instrumentais em milissegundos.

## 8. Arquivos do repositório

- `src/main.cpp`: firmware.
- `platformio.ini`: configuração do PlatformIO.
- `diagram.json`: circuito virtual.
- `libraries.txt`: bibliotecas do Wokwi.
- `wokwi.toml`: configuração do Wokwi CLI.
- `automacao/`: cenários de simulação.
- `node-red/flow.json`: fluxo de recepção MQTT.
- `resultados/testes_funcionais.csv`: resultados das quatro simulações.

## 9. Links

- Projeto Wokwi: https://wokwi.com/projects/478697477338153985
- Vídeo de demonstração: https://youtu.be/L-WPr57OLAE
