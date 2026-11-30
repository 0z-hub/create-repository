#define LED_PIN 9        // 对应你 UNO 板上的 ~9 引脚

int brightness = 0;      // 当前亮度
int fadeAmount = 5;      // 变化步长

void setup() {
  pinMode(LED_PIN, OUTPUT); 
}

void loop() {
  analogWrite(LED_PIN, brightness);
  brightness = brightness + fadeAmount;

  if (brightness <= 0 || brightness >= 255) {
    fadeAmount = -fadeAmount; 
  }

  delay(30); // 控制呼吸速度，数字越大越慢
}