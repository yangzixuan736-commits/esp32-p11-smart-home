#include "Board.h"
#include "Panel.h"
#include "Page.h"
#include <esp_timer.h>

const int duty[] = {0, 55, 75, 100};
int lamp = 0, fanStep = 0;
esp_timer_handle_t auxTimer = nullptr;
volatile bool auxOn = false;
uint32_t auxSince = 0;

void turnLamp(int which) {
  lamp = which;
  switch (lamp) {
    case 1: board::color(110, 54, 17); break;
    case 2: board::color(95, 95, 95); break;
    case 3: board::color(14, 5, 1); break;
    default: board::color(0, 0, 0);
  }
}

void turnFan(int which) {
  fanStep = which;
  board::fan(duty[fanStep]);
}

// 定时器运行在 ESP 系统任务中，网页阻塞也能关断继电器。
void cutAux(void *) {
  board::relay(false);
  auxOn = false;
}

bool turnAux(bool on) {
  if (!on) {
    if (auxTimer) esp_timer_stop(auxTimer);
    cutAux(nullptr);
  } else if (!auxOn) {
    if (!auxTimer || esp_timer_start_once(auxTimer, 60000000ULL) != ESP_OK) return false;
    auxSince = millis();
    auxOn = true;
    board::relay(true);
  }
  return true;
}

void state() {
  bool active = auxOn;
  uint32_t age = millis() - auxSince;
  int left = active && age < 60000 ? (60999 - age) / 1000 : 0;
  char json[108];
  snprintf(json, sizeof(json), "{\"lamp\":%d,\"fan\":%d,\"duty\":%d,\"aux\":%d,\"left\":%d}",
           lamp, fanStep, duty[fanStep], active, left);
  respond(json);
}

void control() {
  int v;
  if (numberArg("lamp", 0, 3, v)) turnLamp(v);
  else if (numberArg("fan", 0, 3, v)) turnFan(v);
  else if (numberArg("aux", 0, 1, v)) {
    if (!turnAux(v != 0)) return reject("计时器异常，辅助输出禁用");
  } else if (numberArg("scene", 0, 2, v)) {
    turnAux(false);
    turnLamp(v == 2 ? 3 : v);
    turnFan(v == 1 ? 2 : 0);
  } else return reject("请检查操作参数");
  state();
}

void setup() {
  Serial.begin(115200);
  board::beginRelay();
  board::relay(false);
  board::beginFan();
  board::fan(0);
  board::beginPixels();
  turnLamp(0);
  esp_timer_create_args_t t = {};
  t.callback = cutAux;
  t.name = "auxOff";
  if (esp_timer_create(&t, &auxTimer) != ESP_OK) auxTimer = nullptr;
  beginPanel(PAGE, state, control);
}

void loop() {
  http.handleClient();
  delay(2);
}
