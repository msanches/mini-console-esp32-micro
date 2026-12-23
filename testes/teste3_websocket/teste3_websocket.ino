// Teste 3 - Bluepad32 (BSP-D3) + Wi-Fi + WebSocket: pacote de 3 bytes.
// byte0 = jogador | byte1 = direcional+acao | byte2 = ombros+start/select
#include <Bluepad32.h>
#include <WiFi.h>
#include <ESPmDNS.h>
#include <AsyncTCP.h>
#include <ESPAsyncWebServer.h>

const char* SSID  = "SEU_WIFI";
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
    if (controles[i] == ctl) controles[i] = nullptr;
}

// Traduz o BSP-D3 (posicao fisica) para o layout do SNES.
void montaPacote(ControllerPtr ctl, int jogador, uint8_t pacote[3]) {
  uint8_t b1 = 0, b2 = 0;
  if ((ctl->dpad() & DPAD_UP)    || ctl->axisY() < -200) b1 |= 0x01;
  if ((ctl->dpad() & DPAD_DOWN)  || ctl->axisY() >  200) b1 |= 0x02;
  if ((ctl->dpad() & DPAD_LEFT)  || ctl->axisX() < -200) b1 |= 0x04;
  if ((ctl->dpad() & DPAD_RIGHT) || ctl->axisX() >  200) b1 |= 0x08;
  if (ctl->a()) b1 |= 0x10;  // BSP-D3 A (baixo)   -> SNES B
  if (ctl->b()) b1 |= 0x20;  // BSP-D3 B (direita) -> SNES A
  if (ctl->x()) b1 |= 0x40;  // BSP-D3 X (esquerda)-> SNES Y
  if (ctl->y()) b1 |= 0x80;  // BSP-D3 Y (topo)    -> SNES X
  if (ctl->l1() || ctl->l2()) b2 |= 0x01;  // LB ou LT -> L
  if (ctl->r1() || ctl->r2()) b2 |= 0x02;  // RB ou RT -> R
  if (ctl->miscSelect()) b2 |= 0x04;       // SELECT -> Select
  if (ctl->miscStart())  b2 |= 0x08;       // START  -> Start
  pacote[0] = jogador; pacote[1] = b1; pacote[2] = b2;
}

const char PAGINA[] PROGMEM = R"HTML(
<!doctype html><html lang="pt-BR"><meta charset="utf-8"><title>Teste 3</title>
<body style="font-family:sans-serif;text-align:center;padding-top:8vh">
<h1>Teste do WebSocket</h1>
<p id="status">conectando...</p>
<p id="bytes" style="font-family:monospace;font-size:2rem">-- -- --</p>
<p id="botoes" style="font-size:1.4rem;font-weight:bold"></p>
<script>
const nomes1 = ["CIMA","BAIXO","ESQ","DIR","B","A","Y","X"];
const nomes2 = ["L","R","SELECT","START"];
const ws = new WebSocket("ws://" + location.host + "/ws");
ws.binaryType = "arraybuffer";
ws.onopen = () => status.textContent = "WebSocket conectado - aperte botoes no BSP-D3";
ws.onclose = () => status.textContent = "WebSocket fechado";
ws.onmessage = (ev) => {
  const p = new Uint8Array(ev.data);
  bytes.textContent = [...p].map(b => b.toString(16).padStart(2,"0")).join(" ");
  const ativos = [];
  nomes1.forEach((n,i) => { if (p[1] >> i & 1) ativos.push(n); });
  nomes2.forEach((n,i) => { if (p[2] >> i & 1) ativos.push(n); });
  botoes.textContent = "Jogador " + (p[0]+1) + ": " + (ativos.join(" + ") || "(nada)");
};
</script></body></html>
)HTML";

void setup() {
  Serial.begin(115200);
  WiFi.mode(WIFI_STA);
  WiFi.begin(SSID, SENHA);
  while (WiFi.status() != WL_CONNECTED) delay(300);
  Serial.printf("IP: %s\n", WiFi.localIP().toString().c_str());
  MDNS.begin("miniconsole");
  ws.onEvent([](AsyncWebSocket*, AsyncWebSocketClient* client,
                AwsEventType type, void*, uint8_t*, size_t) {
    if (type == WS_EVT_CONNECT)
      Serial.printf("Navegador conectado (id %u)\n", client->id());
  });
  server.addHandler(&ws);
  server.on("/", HTTP_GET, [](AsyncWebServerRequest* req) {
    req->send_P(200, "text/html", PAGINA);
  });
  server.begin();
  BP32.setup(&onConectou, &onDesconectou);
  BP32.enableVirtualDevice(false);
  Serial.println("Pronto: abra o IP da placa e aperte botoes.");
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
      Serial.printf("pacote J%d: %02x %02x %02x\n", i+1, pacote[0], pacote[1], pacote[2]);
    }
  }
  ws.cleanupClients();
  delay(5);
}
