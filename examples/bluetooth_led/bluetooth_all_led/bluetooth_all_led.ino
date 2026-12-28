
#include <SoftwareSerial.h>

// 建立 HC-05 藍牙通訊
// D10 接收資料，D11 傳送資料
SoftwareSerial bluetooth(10, 11);

// 設定三顆 LED 的腳位

const int greenLED = 2;   // 綠色 LED
const int greenLED2 = 3;   // 綠色2 LED
const int yellowLED = 4;  // 黃色 LED
const int orangeLED = 5;  // 橙色色 LED
const int redLED = 6;     // 紅色 LED



void setup() {
  // 設定 LED 為輸出模式
  pinMode(redLED, OUTPUT);
  pinMode(greenLED, OUTPUT);
  pinMode(yellowLED, OUTPUT);
  pinMode(greenLED2, OUTPUT);
  pinMode(orangeLED, OUTPUT);

  // 初始化 LED，全部關閉
  digitalWrite(redLED, LOW);
  digitalWrite(greenLED, LOW);
  digitalWrite(yellowLED, LOW);
  digitalWrite(greenLED2, LOW);
  digitalWrite(orangeLED, LOW);

  // 啟動電腦序列監控
  Serial.begin(9600);

  // 啟動 HC-05 藍牙通訊
  bluetooth.begin(9600);

  Serial.println("五色 LED 藍牙控制啟動");
  bluetooth.println("五色 LED 控制已準備完成");
}

void loop() {
  // 檢查手機是否傳送藍牙指令
  if (bluetooth.available()) {
    char command = bluetooth.read();

    // 顯示收到的指令
    Serial.print("收到指令：");
    Serial.println(command);

    // 綠色 LED 控制
    if (command == '1') {
      digitalWrite(greenLED, HIGH);
      bluetooth.println("green LED ON");
    }
    else if (command == 'a') {
      digitalWrite(greenLED, LOW);
      bluetooth.println("green LED OFF");
    }

    // 綠色2 LED 控制
    else if (command == '2') {
      digitalWrite(greenLED2, HIGH);
      bluetooth.println("Green LED ON");
    }
    else if (command == 'b') {
      digitalWrite(greenLED2, LOW);
      bluetooth.println("Green LED OFF");
    }

    // 黃色 LED 控制
    else if (command == '3') {
      digitalWrite(yellowLED, HIGH);
      bluetooth.println("Yellow LED ON");
    }
    else if (command == 'c') {
      digitalWrite(yellowLED, LOW);
      bluetooth.println("Yellow LED OFF");
    }

    // 橙色 LED 控制
    else if (command == '4') {
      digitalWrite(orangeLED, HIGH);
      bluetooth.println("orange LED ON");
    }
    else if (command == 'd') {
      digitalWrite(orangeLED, LOW);
      bluetooth.println("orange LED OFF");
    }

    // 紅色 LED 控制
    else if (command == '5') {
      digitalWrite(redLED, HIGH);
      bluetooth.println("red LED ON");
    }
    else if (command == 'e') {
      digitalWrite(redLED, LOW);
      bluetooth.println("red LED OFF");
    }
  }
}
