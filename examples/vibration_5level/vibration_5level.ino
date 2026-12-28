
/*
  專題名稱：遠端振動監測與警報控制系統
  功能：
  1. 使用 SW-420 偵測震動
  2. 每 2 秒統計一次震動觸發次數
  3. 根據震動次數判斷五個等級
  4. 使用五顆 LED 顯示目前等級
  5. 達到第五級時啟動有源蜂鳴器
  6. 停止震動後自動解除警報
*/

// ================================
// 一、設定 Arduino 腳位
// ================================

// 五顆 LED 的腳位：綠、綠、黃、橘、紅
const int ledPins[] = {2, 3, 4, 5, 6};

// SW-420 震動感測器 DO 接 D7
const int sensorPin = 7;

// 有源蜂鳴器正極接 D8
const int buzzerPin = 8;


// ================================
// 二、設定震動偵測參數
// ================================

// 每 2 秒統計一次震動次數
const unsigned long sampleInterval = 2000;

// 防止短時間內重複計數（毫秒）
const unsigned long debounceTime = 80;

// 記錄上一次感測器狀態
int lastSensorState = HIGH;

// 記錄震動觸發次數
unsigned long vibrationCount = 0;

// 記錄上一次觸發時間
unsigned long lastTriggerTime = 0;

// 記錄統計開始時間
unsigned long startTime = 0;

// 記錄目前震動等級
int vibrationLevel = 0;


// ================================
// 三、設定 LED 與蜂鳴器輸出
// ================================

void updateOutputs() {

  // 根據目前等級控制五顆 LED
  for (int i = 0; i < 5; i++) {

    if (i < vibrationLevel) {
      digitalWrite(ledPins[i], HIGH); // 點亮 LED
    }
    else {
      digitalWrite(ledPins[i], LOW);  // 關閉 LED
    }
  }

  // 只有第五級才啟動蜂鳴器
  if (vibrationLevel == 5) {
    digitalWrite(buzzerPin, HIGH); // 蜂鳴器響
  }
  else {
    digitalWrite(buzzerPin, LOW);  // 蜂鳴器停止
  }
}


// ================================
// 四、設定震動等級判斷
// ================================

int calculateLevel(unsigned long count) {

  // 0 次：沒有震動
  if (count == 0) {
    return 0;
  }

  // 1～2 次：第一級
  else if (count <= 2) {
    return 1;
  }

  // 3～4 次：第二級
  else if (count <= 4) {
    return 2;
  }

  // 5～6 次：第三級
  else if (count <= 6) {
    return 3;
  }

  // 7～8 次：第四級
  else if (count <= 8) {
    return 4;
  }

  // 9 次以上：第五級
  else {
    return 5;
  }
}


// ================================
// 五、初始化設定
// ================================

void setup() {

  // 啟動序列監控
  Serial.begin(9600);

  // 設定五顆 LED 為輸出
  for (int i = 0; i < 5; i++) {
    pinMode(ledPins[i], OUTPUT);
    digitalWrite(ledPins[i], LOW);
  }

  // 設定 SW-420 為輸入
  pinMode(sensorPin, INPUT);

  // 設定蜂鳴器為輸出
  pinMode(buzzerPin, OUTPUT);
  digitalWrite(buzzerPin, LOW);

  // 讀取感測器初始狀態
  lastSensorState = digitalRead(sensorPin);

  // 記錄統計開始時間
  startTime = millis();

  Serial.println("五級振動監測系統啟動");
  Serial.println("等待震動訊號...");
}


// ================================
// 六、主要執行程式
// ================================

void loop() {

  // 取得目前運行時間
  unsigned long currentTime = millis();

  // 讀取 SW-420 狀態
  int sensorState = digitalRead(sensorPin);


  // ------------------------------
  // 1. 偵測震動訊號
  // ------------------------------

  // 偵測 HIGH 變成 LOW 的下降沿
  if (lastSensorState == HIGH && sensorState == LOW) {

    // 確認距離上一次觸發已超過 80 毫秒
    if (currentTime - lastTriggerTime >= debounceTime) {

      // 震動次數加 1
      vibrationCount++;

      // 更新上一次觸發時間
      lastTriggerTime = currentTime;
    }
  }

  // 更新感測器狀態
  lastSensorState = sensorState;


  // ------------------------------
  // 2. 每 2 秒進行一次等級判斷
  // ------------------------------

  if (currentTime - startTime >= sampleInterval) {

    // 根據震動次數計算目前等級
    vibrationLevel = calculateLevel(vibrationCount);

    // 更新 LED 和蜂鳴器
    updateOutputs();


    // ------------------------------
    // 3. 顯示序列監控資料
    // ------------------------------

    Serial.print("震動次數：");
    Serial.print(vibrationCount);

    Serial.print(" | 目前等級：");
    Serial.println(vibrationLevel);


    // ------------------------------
    // 4. 重置統計資料
    // ------------------------------

    vibrationCount = 0;

    // 更新下一次統計開始時間
    startTime = currentTime;
  }
}
