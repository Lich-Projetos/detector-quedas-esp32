# Resultados dos testes

Os quatro registros abaixo correspondem às simulações completas realizadas em 27/11/2026 no Wokwi.

Em todas as simulações:
- O ESP32 identificou a sequência configurada para possível queda.
- O alerta MQTT foi recebido no Node-RED.
- O buzzer emitiu o aviso sonoro.

Os valores de impacto foram lidos do campo `impacto_g` das mensagens recebidas no Node-RED.

Média dos impactos: 2,40 g.

Os tempos `tempo_ms` enviados no JSON representam o tempo decorrido desde o início da simulação, não a latência da comunicação. Os tempos de resposta indicados no artigo são estimativas orientativas e não medições instrumentais.
