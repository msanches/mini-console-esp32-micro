// Teste 1 - Bluepad32 + BSP-D3: parear e imprimir botoes no serial.
// Placa: menu esp32_bluepad32 -> ESP32-S3 Dev Board.
// USB CDC On Boot: Enabled. Serial em 115200.
#include <Bluepad32.h>

ControllerPtr controles[BP32_MAX_GAMEPADS];

void onConectou(ControllerPtr ctl) {
  for (int i = 0; i < BP32_MAX_GAMEPADS; i++) {
    if (controles[i] == nullptr) {
      Serial.printf("Controle conectado no slot %d: %s\n", i, ctl->getModelName().c_str());
      controles[i] = ctl;
      ctl->setPlayerLEDs(1 << i);
      return;
    }
  }
  Serial.println("Controle conectou, mas nao ha slot livre.");
}

void onDesconectou(ControllerPtr ctl) {
  for (int i = 0; i < BP32_MAX_GAMEPADS; i++) {
    if (controles[i] == ctl) {
      Serial.printf("Controle do slot %d desconectou.\n", i);
      controles[i] = nullptr;
    }
  }
}

void setup() {
  Serial.begin(115200);
  Serial.printf("Bluepad32 %s - aguardando BSP-D3...\n", BP32.firmwareVersion());
  Serial.println("Ligue o BSP-D3 em X + HOME (2 s, a partir do desligado).");
  BP32.setup(&onConectou, &onDesconectou);
  BP32.enableVirtualDevice(false);
  // Se o controle ja foi pareado com outro aparelho e nao conecta,
  // descomente, grave uma vez, e comente de novo:
  // BP32.forgetBluetoothKeys();
}

void loop() {
  if (BP32.update()) {
    for (int i = 0; i < BP32_MAX_GAMEPADS; i++) {
      ControllerPtr ctl = controles[i];
      if (ctl && ctl->isConnected() && ctl->hasData() && ctl->isGamepad()) {
        Serial.printf("slot=%d dpad=0x%02x botoes=0x%04x misc=0x%02x "
                      "A=%d B=%d X=%d Y=%d L1=%d R1=%d L2=%d R2=%d "
                      "start=%d select=%d eixoX=%d eixoY=%d\n",
                      i, ctl->dpad(), ctl->buttons(), ctl->miscButtons(),
                      ctl->a(), ctl->b(), ctl->x(), ctl->y(),
                      ctl->l1(), ctl->r1(), ctl->l2(), ctl->r2(),
                      ctl->miscStart(), ctl->miscSelect(),
                      ctl->axisX(), ctl->axisY());
      }
    }
  }
  delay(15);
}
