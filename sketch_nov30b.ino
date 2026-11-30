#include <TM1637.h>

// ================= 引脚定义 =================
#define PIN_RED     8
#define PIN_YELLOW  7
#define PIN_GREEN   6
#define CLK         10
#define DIO         9
#define EMERGENCY_PIN 2  // 紧急控制引脚

TM1637 tm1637(CLK, DIO);

// ================= 全局变量 =================
volatile int trafficState = 0; 
volatile bool emergencyFlag = false;    // 是否处于紧急状态
volatile bool emergencyTrigger = false; // 中断触发标志（告诉主循环该处理了）
int countdown = 0; 

const int TIME_RED = 10;
const int TIME_YELLOW = 3;
const int TIME_GREEN = 8;

unsigned long previousMillis = 0;
unsigned long blinkMillis = 0; // 报警闪烁计时
bool blinkState = false;
int8_t TimeDisp[4] = {0, 0, 0, 0};

void setup() {
  Serial.begin(9600);
  
  // 1. 初始化 LED
  pinMode(PIN_RED, OUTPUT);
  pinMode(PIN_YELLOW, OUTPUT);
  pinMode(PIN_GREEN, OUTPUT);
  digitalWrite(PIN_RED, LOW);
  digitalWrite(PIN_YELLOW, LOW);
  digitalWrite(PIN_GREEN, LOW);

  // 2. 初始化数码管
  tm1637.init();
  tm1637.set(4); 

  // 3. 初始化中断
  pinMode(EMERGENCY_PIN, INPUT_PULLUP); 
  // 使用 CHANGE (改变) 触发，这样插上GND和拔下GND都会触发一次
  attachInterrupt(digitalPinToInterrupt(EMERGENCY_PIN), emergencyISR, CHANGE);

  Serial.println("交通灯系统启动！");
  Serial.println("拔插D2到GND的导线可切换紧急状态。");
  
  changeState(0);
  previousMillis = millis();
}

void loop() {
  // ================= 处理紧急状态 =================
  if (emergencyTrigger) {
    emergencyTrigger = false;       // 清除触发标志
    emergencyFlag = !emergencyFlag; // 切换状态

    if (emergencyFlag) {
      Serial.println("!!! 紧急状态触发！ !!!");
      // 将数码管全部显示为横杠 "----"
      tm1637.display(0, 10); tm1637.display(1, 10);
      tm1637.display(2, 10); tm1637.display(3, 10);
      // 初始点亮所有灯
      digitalWrite(PIN_RED, HIGH);
      digitalWrite(PIN_YELLOW, HIGH);
      digitalWrite(PIN_GREEN, HIGH);
    } else {
      Serial.println(">>> 解除紧急状态，恢复交通 <<<");
      changeState(0); 
      previousMillis = millis();
    }
  }

  // 如果是紧急状态，执行闪烁，并跳过正常的倒计时
  if (emergencyFlag) {
    if (millis() - blinkMillis >= 300) { 
      blinkMillis = millis();
      blinkState = !blinkState;
      digitalWrite(PIN_RED, blinkState);
      digitalWrite(PIN_YELLOW, blinkState);
      digitalWrite(PIN_GREEN, blinkState);
    }
    return; // 不执行下方正常的交通灯逻辑
  }

  // ================= 正常交通灯逻辑 =================
  if (millis() - previousMillis >= 1000) {
    previousMillis = millis();
    countdown--;
    if (countdown <= 0) {
      changeState((trafficState + 1) % 3);
    }
    updateDisplay();
  }
}

// ================= 辅助函数 =================
void updateDisplay() {
  int displayNumber = countdown;
  TimeDisp[0] = displayNumber / 1000;
  TimeDisp[1] = (displayNumber / 100) % 10;
  TimeDisp[2] = (displayNumber / 10) % 10;
  TimeDisp[3] = displayNumber % 10;
  
  tm1637.display(0, TimeDisp[0]);
  tm1637.display(1, TimeDisp[1]); 
  tm1637.display(2, TimeDisp[2]);
  tm1637.display(3, TimeDisp[3]);
}

void changeState(int newState) {
  trafficState = newState;
  digitalWrite(PIN_RED, LOW);
  digitalWrite(PIN_YELLOW, LOW);
  digitalWrite(PIN_GREEN, LOW);

  switch(trafficState) {
    case 0: 
      digitalWrite(PIN_RED, HIGH);
      countdown = TIME_RED;
      Serial.println("当前状态：红灯");
      break;
    case 1: 
      digitalWrite(PIN_YELLOW, HIGH);
      countdown = TIME_YELLOW;
      Serial.println("当前状态：黄灯");
      break;
    case 2: 
      digitalWrite(PIN_GREEN, HIGH);
      countdown = TIME_GREEN;
      Serial.println("当前状态：绿灯");
      break;
  }
  updateDisplay();
}

// ================= 中断服务函数（极简） =================
void emergencyISR() {
  emergencyTrigger = true; // 只做一件事：通知主循环
}