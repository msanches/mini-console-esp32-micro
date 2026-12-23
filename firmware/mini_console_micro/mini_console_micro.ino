// Mini Console ESP32 Micro (v2) - sketch final
// BSP-D3 (Bluepad32) -> pacote de 3 bytes -> WebSocket -> navegador (EmulatorJS)
// Pagina no LittleFS (data/index.html). ROM fica no computador.
#include <Bluepad32.h>
#include <WiFi.h>
#include <ESPmDNS.h>
#include <LittleFS.h>
#include <AsyncTCP.h>
#include <ESPAsyncWebServer.h>

const char* SSID  = "SEU_WIFI";   // rede 2,4 GHz
const char* SENHA = "SUA_SENHA";

AsyncWebServer server(80);
AsyncWebSocket ws("/ws");
ControllerPtr controles[BP32_MAX_GAMEPADS];
uint8_t ultimoPacote[2][3] = {{0,0,0},{1,0,0}};

void onConectou(ControllerPtr ctl) {
  for (int i = 0; i < BP32_MAX_GAMEPADS; i++)
    if (controles[i] == nullptr) {
      controles[i] = ctl;
      ctl->setPlayerLEDs(1 << i);
      Serial.printf("Controle no slot %d: %s\n", i, ctl->getModelName().c_str());
      return;
    }
}
void onDesconectou(ControllerPtr ctl) {
  for (int i = 0; i < BP32_MAX_GAMEPADS; i++)
    if (controles[i] == ctl) {
      controles[i] = nullptr;
      if (i < 2) {  // solta tudo no navegador, sem botao fantasma
        uint8_t solto[3] = {(uint8_t)i, 0, 0};
        memcpy(ultimoPacote[i], solto, 3);
        ws.binaryAll(solto, 3);
      }
      Serial.printf("Controle do slot %d desconectou.\n", i);
    }
}

void montaPacote(ControllerPtr ctl, int jogador, uint8_t pacote[3]) {
  uint8_t b1 = 0, b2 = 0;
  if ((ctl->dpad() & DPAD_UP)    || ctl->axisY() < -200) b1 |= 0x01;
  if ((ctl->dpad() & DPAD_DOWN)  || ctl->axisY() >  200) b1 |= 0x02;
  if ((ctl->dpad() & DPAD_LEFT)  || ctl->axisX() < -200) b1 |= 0x04;
  if ((ctl->dpad() & DPAD_RIGHT) || ctl->axisX() >  200) b1 |= 0x08;
  if (ctl->a()) b1 |= 0x10;  // A (baixo)    -> SNES B
  if (ctl->b()) b1 |= 0x20;  // B (direita)  -> SNES A
  if (ctl->x()) b1 |= 0x40;  // X (esquerda) -> SNES Y
  if (ctl->y()) b1 |= 0x80;  // Y (topo)     -> SNES X
  if (ctl->l1() || ctl->l2()) b2 |= 0x01;
  if (ctl->r1() || ctl->r2()) b2 |= 0x02;
  if (ctl->miscSelect()) b2 |= 0x04;
  if (ctl->miscStart())  b2 |= 0x08;
  pacote[0] = jogador; pacote[1] = b1; pacote[2] = b2;
}

void setup() {
  Serial.begin(115200);
  Serial.printf("Bluepad32 %s\n", BP32.firmwareVersion());
  if (!LittleFS.begin(true))
    Serial.println("LittleFS nao montou: confira o Partition Scheme e grave data/.");
  else if (!LittleFS.exists("/index.html"))
    Serial.println("Sem /index.html no LittleFS: grave a pasta data/ com o plugin.");
  WiFi.mode(WIFI_STA);
  WiFi.begin(SSID, SENHA);
  Serial.print("Wi-Fi");
  while (WiFi.status() != WL_CONNECTED) { delay(400); Serial.print("."); }
  Serial.printf("\nIP: %s\n", WiFi.localIP().toString().c_str());
  if (MDNS.begin("miniconsole")) Serial.println("Abra http://miniconsole.local");
  ws.onEvent([](AsyncWebSocket*, AsyncWebSocketClient* client,
                AwsEventType type, void* arg, uint8_t* data, size_t len) {
    if (type == WS_EVT_CONNECT) {
      Serial.printf("Navegador conectado (id %u)\n", client->id());
      client->binary(ultimoPacote[0], 3);
      client->binary(ultimoPacote[1], 3);
    } else if (type == WS_EVT_DATA && len == 4 && memcmp(data, "ping", 4) == 0) {
      client->text("pong");
    }
  });
  server.addHandler(&ws);
  server.serveStatic("/", LittleFS, "/").setDefaultFile("index.html");
  server.begin();
  BP32.setup(&onConectou, &onDesconectou);
  BP32.enableVirtualDevice(false);
  Serial.println("Mini console no ar.");
}

void loop() {
  BP32.update();
  for (int i = 0; i < 2; i++) {
    ControllerPtr ctl = controles[i];
    uint8_t pacote[3] = {(uint8_t)i, 0, 0};
    if (ctl && ctl->isConnected() && ctl->isGamepad())
      montaPacote(ctl, i, pacote);
    if (memcmp(pacote, ultimoPacote[i], 3) != 0) {
      memcpy(ultimoPacote[i], pacote, 3);
      ws.binaryAll(pacote, 3);
    }
  }
  ws.cleanupClients();
  delay(5);
}