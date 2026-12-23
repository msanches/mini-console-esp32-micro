# Mini Console ESP32 Micro

Um mini console retrô com uma placa ESP32-S3 micro (formato SuperMini) e um controle Bluetooth telescópico BSP-D3.

A placa **não emula** os jogos. Ela faz duas coisas:

1. Serve, pela rede Wi-Fi local, uma página web guardada na própria flash (LittleFS).
2. Lê o controle Bluetooth (BLE) com a biblioteca Bluepad32 e envia os botões para o navegador por WebSocket, em pacotes de 3 bytes.

Quem emula é o navegador do computador, com o [EmulatorJS](https://emulatorjs.org/). A ROM é escolhida no computador, lida localmente pelo navegador e nunca enviada para a placa.

## Sistemas suportados

O sistema é detectado automaticamente pela extensão do arquivo (inclusive dentro de ZIP):

| Sistema | Formatos |
|---|---|
| SNES | `.sfc` `.smc` `.fig` `.swc` |
| NES | `.nes` `.fds` |
| Game Boy Advance | `.gba` |
| Mega Drive | `.md` `.gen` `.smd` |
| Master System | `.sms` |
| Game Gear | `.gg` |
| PC Engine | `.pce` |
| MSX | `.rom` `.mx1` `.mx2` `.dsk` `.cas` |
| PlayStation 1 | `.cue` `.bin` `.img` `.chd` `.pbp` |

## Hardware

- ESP32-S3 micro (SuperMini).
- Controle BSP-D3 (telescópico, dual mode EDR/BLE), usado no modo **X + HOME** (Android padrão HID, BLE).
- Rede Wi-Fi 2,4 GHz.

> Controles só Bluetooth clássico (BR/EDR) não conectam no ESP32-S3, que só tem BLE. Controle de Xbox 360 sem fio usa protocolo proprietário de 2,4 GHz e também não conecta direto.

## Software

- [Arduino IDE 2.x](https://www.arduino.cc/en/software)
- Pacote de placas **esp32_bluepad32** 4.1.0 (core Arduino-ESP32 próprio, baseado no 2.0.17). URL do índice para *Preferências → URLs adicionais*:
  `https://raw.githubusercontent.com/ricardoquesada/esp32-arduino-lib-builder/master/bluepad32_files/package_esp32_bluepad32_index.json`
- Bibliotecas [AsyncTCP](https://github.com/ESP32Async/AsyncTCP) e [ESPAsyncWebServer](https://github.com/ESP32Async/ESPAsyncWebServer)
- Plugin [arduino-littlefs-upload](https://github.com/earlephilhower/arduino-littlefs-upload/releases) para gravar a página no LittleFS

## Como gravar

São **duas gravações separadas**: a página no LittleFS e o firmware.

1. Abra `firmware/mini_console_micro/mini_console_micro.ino` e troque `SEU_WIFI` / `SUA_SENHA` pelos dados da sua rede 2,4 GHz. **Nunca commite essa alteração**: antes de publicar ou compartilhar o código, volte para os textos de exemplo.
2. Selecione a placa em *Ferramentas → Placa → esp32_bluepad32 → ESP32-S3 Dev Board* e a porta COM correta.
3. Em *Partition Scheme*, escolha **Minimal SPIFFS (1.9MB APP/190KB SPIFFS)**.
4. Compile uma vez. Feche o monitor serial.
5. `Ctrl+Shift+P` → **Upload LittleFS to Pico/ESP8266/ESP32** (grava `data/index.html`).
6. Grave o sketch pelo botão normal de upload.
7. Abra o monitor serial em 115200 e anote o IP da placa.
8. Ligue o BSP-D3 com **X + HOME** por 2 segundos, a partir do desligado.
9. No navegador, abra `http://IP_DA_PLACA`, confira os botões no painel da página e escolha a sua ROM.

## Testes de bring-up (aprendizagem em camadas)

Antes do firmware final, a pasta `testes/` traz os três sketches que isolam cada camada, na ordem em que o projeto foi validado na bancada. Cada sketch fica na pasta com o mesmo nome dele, como o Arduino IDE exige:

1. `testes/teste1_bspd3/` — pareia o BSP-D3 (X + HOME) e imprime os botões no serial. Prova o controle.
2. `testes/teste2_servidor/` — servidor web com página embutida. Prova Wi-Fi e servidor.
3. `testes/teste3_websocket/` — WebSocket mandando o pacote de 3 bytes para uma página simples. Prova o caminho dos botões até o navegador.

Só depois vem o Teste 4, o emulador completo, que é o próprio firmware final com a página no LittleFS. Se algo falhar no conjunto, volte ao teste da camada correspondente: o erro fica isolado.

## Estrutura

```
testes/
├── teste1_bspd3/teste1_bspd3.ino
├── teste2_servidor/teste2_servidor.ino
└── teste3_websocket/teste3_websocket.ino
firmware/mini_console_micro/
├── mini_console_micro.ino   # firmware: Bluepad32 + Wi-Fi + servidor + WebSocket
└── data/
    └── index.html           # página do emulador (EmulatorJS via CDN)
```

## Protocolo dos botões

Pacote binário de 3 bytes por WebSocket, enviado só quando algo muda:

- byte 0: jogador (0 ou 1)
- byte 1: cima, baixo, esquerda, direita, B, A, Y, X (layout SNES)
- byte 2: L, R, Select, Start

A página injeta os botões direto no núcleo do EmulatorJS (`gameManager.simulateInput`), exceto no Mega Drive, onde usa teclas virtuais (S/X/Z = A/B/C, Q/A/E = X/Y/Z) por causa do esquema de controle do Genesis na versão estável do EmulatorJS.

## Problemas comuns

- **Controle não reconecta depois de trocar de modo ou de placa:** desligue o controle segurando HOME por 5 s, aperte o RESET da placa e religue o controle em X + HOME.
- **Modo A + HOME (ShootingPlus) conecta mas os botões vêm zerados:** esse modo não serve; use X + HOME.
- **Serial mudo:** ative *USB CDC On Boot* em Ferramentas e reabra o monitor (a porta COM pode mudar).
- **`miniconsole.local` não abre:** use o IP da placa; o mDNS nem sempre resolve no Windows.
- **Sem som:** clique na área do jogo e confira o volume na barra do EmulatorJS.
- **Erro `redefinition of 'void setup()'`:** cada sketch na sua pasta; o Arduino junta todos os `.ino` da mesma pasta.

## Licença

MIT. Veja [LICENSE](LICENSE). ROMs não são distribuídas neste repositório; use apenas cópias dos seus próprios jogos.
