
#include <SoftwareSerial.h>

// ==========================================
// 1. 硬體接腳設定
// ==========================================

SoftwareSerial bluetooth(10, 11);

const int ledPins[] = {2, 3, 4, 5, 6};
const int ledCount = 5;

const int sensorPin = 7;
const int buzzerPin = 8;


// ==========================================
// 2. 系統模式與狀態
// ==========================================

bool autoMode = true;
bool sensorEnabled = true;

bool manualBuzzer = false;
bool manualLED[5] = {false, false, false, false, false};


// ==========================================
// 3. 震動偵測設定
// ==========================================

const unsigned long sampleInterval = 2000;
const unsigned long debounceTime = 80;

unsigned long sampleStartTime = 0;
unsigned long lastVibrationTime = 0;

int vibrationCount = 0;
int previousSensorState = HIGH;

int currentLevel = 0;


// ==========================================
// 4. 定時警報設定
// ==========================================

// 蜂鳴器響鈴 2 秒
const unsigned long alarmDuration = 2000;

// 蜂鳴器停止後等待 500 毫秒
const unsigned long alarmCooldownTime = 500;

// 警報狀態
bool alarmActive = false;

// 冷卻狀態
bool alarmCooldown = false;

// 記錄警報開始時間
unsigned long alarmStartTime = 0;

// 記錄冷卻開始時間
unsigned long cooldownStartTime = 0;


// ==========================================
// 5. LED 循序點亮設定
// ==========================================

const unsigned long sequenceInterval = 500;

bool sequenceActive = false;

int sequenceIndex = 0;

unsigned long lastSequenceTime = 0;


// ==========================================
// 6. 關閉全部 LED
// ==========================================

void allLEDOff() {

  for (int i = 0; i < ledCount; i++) {

    digitalWrite(ledPins[i], LOW);

    manualLED[i] = false;
  }
}


// ==========================================
// 7. 停止 LED 循序點亮
// ==========================================

void stopSequence() {

  sequenceActive = false;

  sequenceIndex = 0;
}


// ==========================================
// 8. 終止定時警報
// ==========================================

void stopTimedAlarm() {

  alarmActive = false;

  alarmCooldown = false;

  digitalWrite(buzzerPin, LOW);
}


// ==========================================
// 9. 計算五級振動等級
// ==========================================

int calculateLevel(int count) {

  if (count == 0) {
    return 0;
  }
  else if (count <= 2) {
    return 1;
  }
  else if (count <= 4) {
    return 2;
  }
  else if (count <= 6) {
    return 3;
  }
  else if (count <= 8) {
    return 4;
  }
  else {
    return 5;
  }
}


// ==========================================
// 10. 自動模式 LED 控制
// ==========================================

void updateAutomaticLEDs() {

  // 先關閉全部 LED
  for (int i = 0; i < ledCount; i++) {

    digitalWrite(ledPins[i], LOW);
  }

  // 依照振動等級累積點亮 LED
  for (int i = 0; i < currentLevel; i++) {

    digitalWrite(ledPins[i], HIGH);
  }
}


// ==========================================
// 11. 啟動定時警報
// ==========================================

void startTimedAlarm() {

  // 防止重複啟動警報
  if (alarmActive || alarmCooldown) {
    return;
  }

  alarmActive = true;

  alarmStartTime = millis();

  // 啟動蜂鳴器
  digitalWrite(buzzerPin, HIGH);

  Serial.println("第五級警報啟動！");
  Serial.println("蜂鳴器將鳴叫 2 秒");

  bluetooth.println("ALARM:ON");
}


// ==========================================
// 12. 更新定時警報
// ==========================================

void updateTimedAlarm() {

  // 第一階段：蜂鳴器鳴叫 2 秒
  if (alarmActive) {

    if (millis() - alarmStartTime >= alarmDuration) {

      digitalWrite(buzzerPin, LOW);

      alarmActive = false;

      alarmCooldown = true;

      cooldownStartTime = millis();

      Serial.println("蜂鳴器已停止");

      Serial.println("進入 500ms 冷卻時間");

      bluetooth.println("ALARM:OFF");
    }

    return;
  }


  // 第二階段：等待 500ms
  if (alarmCooldown) {

    if (millis() - cooldownStartTime >= alarmCooldownTime) {

      alarmCooldown = false;

      // 清除舊的震動計數
      vibrationCount = 0;

      // 重新取得感測器目前狀態
      previousSensorState = digitalRead(sensorPin);

      // 重設防抖時間
      lastVibrationTime = millis();

      // 重新開始兩秒統計
      sampleStartTime = millis();

      Serial.println("冷卻完成，恢復 SW-420 監測");

      bluetooth.println("SENSOR:RESUMED");
    }
  }
}


// ==========================================
// 13. 進入自動模式
// ==========================================


void enterAutomaticMode() {

  // 切換至自動模式
  autoMode = true;

  // 自動模式預設重新啟用 SW-420
  sensorEnabled = true;

  // 停止 LED 循序點亮
  stopSequence();

  // 停止之前的警報及冷卻狀態
  stopTimedAlarm();

  // 關閉全部 LED
  allLEDOff();

  // 清除手動蜂鳴器狀態
  manualBuzzer = false;

  digitalWrite(buzzerPin, LOW);

  // 清除舊的震動計數與等級
  vibrationCount = 0;
  currentLevel = 0;

  // 重設感測器狀態
  previousSensorState = digitalRead(sensorPin);
  lastVibrationTime = millis();

  // 重新開始兩秒統計
  sampleStartTime = millis();

  Serial.println("切換至自動模式");
  Serial.println("SW-420 監測已自動啟用");

  bluetooth.println("MODE:AUTO");
  bluetooth.println("SENSOR:ON");
}



// ==========================================
// 14. 進入手動模式
// ==========================================

void enterManualMode() {

  autoMode = false;

  stopSequence();

  stopTimedAlarm();

  allLEDOff();

  manualBuzzer = false;

  digitalWrite(buzzerPin, LOW);

  Serial.println("切換至手動模式");

  bluetooth.println("MODE:MANUAL");
}


// ==========================================
// 15. 手動 LED 控制
// ==========================================

void controlSingleLED(int index, bool state) {

  stopSequence();

  manualLED[index] = state;

  digitalWrite(
    ledPins[index],
    state ? HIGH : LOW
  );
}


// ==========================================
// 16. 啟動 LED 循序點亮
// ==========================================

void startSequence() {

  if (autoMode) {

    enterManualMode();
  }

  stopSequence();

  allLEDOff();

  sequenceActive = true;

  // 立即點亮第一顆 LED
  digitalWrite(ledPins[0], HIGH);

  sequenceIndex = 1;

  lastSequenceTime = millis();

  Serial.println("開始 LED 循序點亮");

  bluetooth.println("LED:SEQUENCE");
}


// ==========================================
// 17. 更新 LED 循序點亮
// ==========================================

void updateSequence() {

  if (!sequenceActive) {
    return;
  }

  if (millis() - lastSequenceTime >= sequenceInterval) {

    lastSequenceTime = millis();

    if (sequenceIndex < ledCount) {

      digitalWrite(ledPins[sequenceIndex], HIGH);

      sequenceIndex++;

      Serial.print("已點亮 LED：");

      Serial.println(sequenceIndex);
    }

    // 五顆全部點亮後保持全亮
    if (sequenceIndex >= ledCount) {

      sequenceActive = false;

      Serial.println("五顆 LED 已全部點亮");

      bluetooth.println("LED:ALL_ON");
    }
  }
}


// ==========================================
// 18. 處理手機藍牙指令
// ==========================================

void processCommand(char command) {

  Serial.print("收到手機指令：");

  Serial.println(command);


  // A：自動模式
  if (command == 'A') {

    enterAutomaticMode();

    return;
  }


  // M：手動模式
  if (command == 'M') {

    enterManualMode();

    return;
  }


  // S：啟用 SW-420
  if (command == 'S') {

    sensorEnabled = true;

    vibrationCount = 0;

    currentLevel = 0;

    sampleStartTime = millis();

    previousSensorState = digitalRead(sensorPin);

    lastVibrationTime = millis();

    Serial.println("SW-420 監測已啟用");

    bluetooth.println("SENSOR:ON");

    return;
  }


  // s：停用 SW-420
  if (command == 's') {

    sensorEnabled = false;

    vibrationCount = 0;

    currentLevel = 0;

    // 停止尚未完成的自動警報
    stopTimedAlarm();

    // 自動模式下關閉感測器控制的輸出
    if (autoMode) {

      allLEDOff();

      digitalWrite(buzzerPin, LOW);
    }

    Serial.println("SW-420 監測已停用");

    bluetooth.println("SENSOR:OFF");

    return;
  }


  // Y：全部 LED 關閉
  if (command == 'Y') {

    enterManualMode();

    stopSequence();

    allLEDOff();

    Serial.println("全部 LED 已關閉");

    bluetooth.println("LED:ALL_OFF");

    return;
  }


  // X：LED 循序點亮
  if (command == 'X') {

    startSequence();

    return;
  }


  // 以下指令只允許手動模式使用
  if (autoMode) {

    bluetooth.println("ERROR:SWITCH_TO_MANUAL");

    return;
  }


  // 1～5：開啟單顆 LED
  if (command >= '1' && command <= '5') {

    int index = command - '1';

    controlSingleLED(index, true);

    bluetooth.println("LED:ON");

    return;
  }


  // a～e：關閉單顆 LED
  if (command >= 'a' && command <= 'e') {

    int index = command - 'a';

    controlSingleLED(index, false);

    bluetooth.println("LED:OFF");

    return;
  }


  // F：開啟蜂鳴器
  if (command == 'F') {

    manualBuzzer = true;

    digitalWrite(buzzerPin, HIGH);

    bluetooth.println("BUZZER:ON");

    return;
  }


  // f：關閉蜂鳴器
  if (command == 'f') {

    manualBuzzer = false;

    digitalWrite(buzzerPin, LOW);

    bluetooth.println("BUZZER:OFF");

    return;
  }


  Serial.println("未知指令");

  bluetooth.println("ERROR:UNKNOWN_COMMAND");
}


// ==========================================
// 19. 接收藍牙指令
// ==========================================

void readBluetooth() {

  while (bluetooth.available() > 0) {

    char command = bluetooth.read();

    if (command == '\n' ||
        command == '\r' ||
        command == ' ') {

      continue;
    }

    processCommand(command);
  }
}


// ==========================================
// 20. 讀取 SW-420
// ==========================================

void readVibrationSensor() {

  // 感測器停用時不計數
  if (!sensorEnabled) {

    previousSensorState = digitalRead(sensorPin);

    return;
  }

  // 自動警報與冷卻期間暫停計數
  if (autoMode && (alarmActive || alarmCooldown)) {

    previousSensorState = digitalRead(sensorPin);

    return;
  }

  int sensorState = digitalRead(sensorPin);

  // 偵測 HIGH -> LOW 下降沿
  if (previousSensorState == HIGH &&
      sensorState == LOW) {

    if (millis() - lastVibrationTime >= debounceTime) {

      vibrationCount++;

      lastVibrationTime = millis();

      Serial.print("震動次數：");

      Serial.println(vibrationCount);
    }
  }

  previousSensorState = sensorState;
}


// ==========================================
// 21. 更新振動等級
// ==========================================

void updateVibrationLevel() {

  if (!sensorEnabled) {
    return;
  }

  // 警報和冷卻期間不進行統計
  if (autoMode && (alarmActive || alarmCooldown)) {
    return;
  }

  if (millis() - sampleStartTime >= sampleInterval) {

    sampleStartTime = millis();

    // 計算目前振動等級
    currentLevel = calculateLevel(vibrationCount);

    Serial.println("--------------------");

    Serial.print("兩秒震動次數：");

    Serial.println(vibrationCount);

    Serial.print("目前振動等級：");

    Serial.println(currentLevel);

    Serial.println("--------------------");

    // 傳送震動數據給手機
    //bluetooth.print("COUNT:");

    //bluetooth.println(vibrationCount);

    //bluetooth.print("LEVEL:");

    sendLevelToApp(currentLevel);
    bluetooth.print("LOG: 振動次數：");
    bluetooth.print(vibrationCount);
    bluetooth.print(" | 振動等級：");
    bluetooth.println(currentLevel);

    // 自動模式才由感測器控制 LED 和蜂鳴器
    if (autoMode) {

      updateAutomaticLEDs();

      // 第五級啟動定時警報
      if (currentLevel >= 5) {

        startTimedAlarm();
      }
      else {

        digitalWrite(buzzerPin, LOW);
      }
    }

    // 清除本次統計數量
    vibrationCount = 0;
  }
}


// ==========================================
// 22. Arduino 初始化
// ==========================================

void setup() {

  Serial.begin(9600);

  bluetooth.begin(9600);

  // 初始化五顆 LED
  for (int i = 0; i < ledCount; i++) {

    pinMode(ledPins[i], OUTPUT);

    digitalWrite(ledPins[i], LOW);
  }

  // 初始化 SW-420
  pinMode(sensorPin, INPUT);

  // 初始化蜂鳴器
  pinMode(buzzerPin, OUTPUT);

  digitalWrite(buzzerPin, LOW);

  previousSensorState = digitalRead(sensorPin);

  sampleStartTime = millis();

  lastVibrationTime = millis();

  Serial.println("========================");

  Serial.println("遠端振動監測與警報控制系統");

  Serial.println("整合版本 1.1");

  Serial.println("系統啟動成功");

  Serial.println("預設模式：自動模式");

  Serial.println("========================");

  bluetooth.println("SYSTEM:READY");

  bluetooth.println("MODE:AUTO");
}

// 將振動等級以純數字傳送給手機 App
void sendLevelToApp(int level) {

  // 只傳送數字，不附加 LEVEL 文字
  bluetooth.println(level);

  // 序列監控顯示傳送結果
  Serial.print("傳送振動等級：");
  Serial.println(level);
}

// ==========================================
// 23. 主程式循環
// ==========================================

void loop() {

  // 1. 接收手機指令
  readBluetooth();

  // 2. 更新定時警報
  updateTimedAlarm();

  // 3. 更新 LED 循序點亮
  updateSequence();

  // 4. 讀取震動感測器
  readVibrationSensor();

  // 5. 更新振動等級
  updateVibrationLevel();

}
