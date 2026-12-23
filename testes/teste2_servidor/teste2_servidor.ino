// Teste 2 - Wi-Fi (station) + servidor web com pagina embutida.
#include <WiFi.h>
#include <ESPmDNS.h>
#include <AsyncTCP.h>
#include <ESPAsyncWebServer.h>

const char* SSID  = "SEU_WIFI";    // rede 2,4 GHz
const char* SENHA = "SUA_SENHA";

AsyncWebServer server(80);

const char PAGINA[] PROGMEM = R"HTML(
<!doctype html><html lang="pt-BR"><meta charset="utf-8">
<title>Teste 2</title>
<body style="font-family:sans-serif;text-align:center;padding-top:15vh">
<h1>O ESP32 micro serviu esta pagina</h1>
<p>Wi-Fi e servidor web funcionando. Proximo: WebSocket.</p>
</body></html>
)HTML";

void setup() {
  Serial.begin(115200);
  WiFi.mode(WIFI_STA);
  WiFi.begin(SSID, SENHA);
  Serial.print("Conectando ao Wi-Fi");
  while (WiFi.status() != WL_CONNECTED) { delay(400); Serial.print("."); }
  Serial.printf("\nIP da placa: %s\n", WiFi.localIP().toString().c_str());
  if (MDNS.begin("miniconsole")) Serial.println("Tambem em http://miniconsole.local");
  server.on("/", HTTP_GET, [](AsyncWebServerRequest* req) {
    req->send_P(200, "text/html", PAGINA);
  });
  server.begin();
  Serial.println("Servidor no ar na porta 80.");
}

void loop() { delay(1000); }
