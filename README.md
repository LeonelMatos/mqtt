# Implementação MQTT

Pequena demonstração do protocolo MQTT numa simulação de casa inteligente. Um Raspberry Pi 4 corre o broker Mosquitto, um ESP32 com sensor de distância publica quando alguém se aproxima da entrada, e outro ESP32 com um LED subscreve e acende. O tráfego é observado com o Wireshark por ssh ao Raspberry Pi.

<img src="https://i.imgur.com/auI7Jdk.jpeg" alt="image1" width="300">
<img src="https://i.imgur.com/in1iqke.jpeg" alt="image2" width="300">

## O que faz

- publisher/: ESP32 com sensor HC-SR04. Deteta presença quando algo está a menos de 30cm e publica o estado.
- subscriber/: ESP32 com LED. Subscreve o tópico de movimento, acende ou apaga o LED e publica o estado da luz.
- O LED do subscriber pisca enquanto liga ao Wi-Fi.

## Tópicos

- casa/porta/estado - presença (ON/OFF), publicado pelo sensor
- casa/luz/estado - ON/OFF/offline da luz

<img src="https://i.imgur.com/V5pIfS2.png" alt="image3" width="450">

## Ligações

Sensor (publisher): VCC → 3.3V, GND → GND, TRIG → GPIO26, ECHO → GPIO27.

LED (subscriber): GPIO13 → resistência 220 Ohm → LED → GND.

## Como usar

1. Em cada pasta, copiar secrets.example.h para secrets.h e preencher o Wi-Fi e o IP do broker.
2. Abrir o projeto no VS Code (extensão Arduino Community Edition), escolher a sketch certa na barra de estado (publisher ou subscriber) e fazer upload. Placa: esp32:esp32:esp32.
3. Garantir que o Mosquitto está a correr no Raspberry Pi.

## Notas

- O ECHO do HC-SR04 está ligado diretamente ao ESP32 e dá 5 V a um pino de 3,3 V. Funciona, mas o correto é usar um divisor de tensão.
- Para ver o tráfego no Wireshark, capturar a porta 1883 no Pi (tcpdump) e abrir no Wireshark por SSH. Filtros úteis: mqtt, mqtt.msgtype == 3 (só PUBLISH).
- Publicar a distância só quando há presença reduz muito o tráfego na captura.
- Os diagramas para o cartaz foram feitos no [Wokwi](https://wokwi.com/)
