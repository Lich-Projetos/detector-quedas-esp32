# Fluxo Node-RED

O arquivo `flow.json` contém o fluxo usado para acompanhar as mensagens MQTT do protótipo.

## Configuração

- Broker: `broker.emqx.io`
- Porta TCP: `1883`
- Tópico de alertas: `mackenzie/iot/queda/prototipo-01/alerta`
- Tópico de status: `mackenzie/iot/queda/prototipo-01/status`

## Importação

1. Abra o Node-RED.
2. No menu, selecione Import.
3. Escolha o arquivo `flow.json`.
4. Importe o fluxo e clique em Deploy.
5. Abra a aba Debug para acompanhar status e alertas.

O broker é público e a conexão não utiliza TLS. Use apenas mensagens de teste, sem dados pessoais.
