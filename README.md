# Arduino 遠端振動監測與警報控制系統

Remote Vibration Monitoring and Alarm Control System

以 Arduino Uno 為核心，搭配 SW-420 振動感測模組、五顆 LED、有源蜂鳴器與 HC-05 藍牙模組，偵測外部振動強度並分級顯示；達到最高級時自動啟動蜂鳴器警報。手機端可透過藍牙（MIT App Inventor 製作的 App）遠端切換自動／手動模式、控制 LED 與蜂鳴器，並即時接收振動等級。

![硬體實體](images/hardware.jpg)

## 功能

- **五級振動分級**：每 2 秒統計一次 SW-420 觸發次數（下降沿偵測、80ms 防抖），換算為 0～5 級，LED 累積點亮顯示等級。
- **自動警報**：達到第 5 級時蜂鳴器鳴叫 2 秒，之後進入 500ms 冷卻並重新開始統計，避免連續誤觸發。
- **自動／手動雙模式**：自動模式由感測器控制 LED 與蜂鳴器；手動模式由手機直接控制每一顆 LED、蜂鳴器與感測器監測啟停。
- **LED 循序點亮**：手動模式下可啟動五顆 LED 每 500ms 依序點亮，全部點亮後保持全亮。
- **雙向藍牙通訊**：Arduino 每 2 秒回傳目前振動等級（0～5 純數字）與狀態訊息（`MODE:AUTO`、`ALARM:ON` 等）給手機 App 顯示。

![手機 App 介面](images/app-screenshot.jpg)

## 硬體清單

| 元件 | 數量 | 用途 |
| --- | --- | --- |
| Arduino Uno | 1 | 系統主控制器 |
| SW-420 振動感測模組 | 1 | 偵測外部振動 |
| HC-05 藍牙模組 | 1 | 手機與 Arduino 無線通訊 |
| 綠色 LED | 2 | 第一、第二級顯示 |
| 黃色 LED | 1 | 第三級顯示 |
| 橘色 LED | 1 | 第四級顯示 |
| 紅色 LED | 1 | 第五級顯示 |
| 有源蜂鳴器 | 1 | 第五級警報／手動控制 |
| 220Ω 電阻 | 5 | LED 限流 |
| 分壓電阻（HC-05 RXD 用） | 1 組 | 將 Arduino 5V 訊號降至約 3.3V |
| 麵包板、杜邦線 | 若干 | 電路連接 |
| Android 手機 | 1 | 執行自製 App 遠端控制 |

## 接線表

| 元件 | Arduino Uno 腳位 |
| --- | --- |
| 第一顆綠色 LED | D2 |
| 第二顆綠色 LED | D3 |
| 黃色 LED | D4 |
| 橘色 LED | D5 |
| 紅色 LED | D6 |
| SW-420 DO | D7 |
| 有源蜂鳴器正極 | D8 |
| HC-05 TXD | D10 |
| HC-05 RXD | D11（經電阻分壓） |
| GND | GND（共地） |

注意事項：

- 每顆 LED 都要串接一個 220Ω 電阻。
- HC-05 的 RXD 為 3.3V 邏輯，Arduino D11 輸出 5V，**必須經電阻分壓後再接入 RXD**，不要直接連接。
- 蜂鳴器與 SW-420 要保持實體距離：實測發現兩者太近時，蜂鳴器發聲的機械振動會干擾感測器，導致無外部敲擊也持續觸發。
- 蜂鳴器負極接 Arduino 另一個 GND，LED 與 SW-420 使用原本的 GND 接線（實測成功的配置）。

## 五級振動等級

程式每 2 秒統計一次振動觸發次數，依下表換算等級：

| 2 秒內觸發次數 | 等級 | LED 顯示 | 蜂鳴器 |
| --- | --- | --- | --- |
| 0 | 0 | 全滅 | — |
| 1～2 | 1 | 亮 1 顆（綠） | — |
| 3～4 | 2 | 亮 2 顆（綠、綠） | — |
| 5～6 | 3 | 亮 3 顆（＋黃） | — |
| 7～8 | 4 | 亮 4 顆（＋橘） | — |
| 9 以上 | 5 | 亮 5 顆（＋紅） | 鳴叫 2 秒後冷卻 500ms |

## 藍牙操作指令

手機 App（或藍牙 Terminal）傳送單一字元指令，鮑率 9600：

| 指令 | 功能 |
| --- | --- |
| `A` | 自動模式（預設，SW-420 自動偵測控制 LED 與蜂鳴器） |
| `M` | 手動模式（手機直接控制） |
| `1`～`5` | 開啟 LED1～LED5（手動模式） |
| `a`～`e` | 關閉 LED1～LED5（手動模式） |
| `X` | 五顆 LED 循序點亮（間隔 500ms） |
| `Y` | 全部 LED 關閉並停止循序點亮 |
| `F` / `f` | 蜂鳴器開啟／關閉（手動模式） |
| `S` / `s` | SW-420 監測啟用／停用 |

Arduino 回傳訊息範例：`SYSTEM:READY`、`MODE:AUTO`、`MODE:MANUAL`、`SENSOR:ON`、`ALARM:ON`、`ALARM:OFF`，以及每 2 秒的振動等級數字與 `LOG:` 統計行。

## 使用方式

1. 依接線表完成硬體接線（注意 HC-05 RXD 分壓、蜂鳴器與感測器保持距離）。
2. 用 Arduino IDE 開啟 `src/Remote_Vibration_System/Remote_Vibration_System.ino`，選擇 Arduino Uno 板子與正確連接埠，上傳程式。
3. 手機藍牙配對 HC-05（常見配對 PIN 為 `1234` 或 `0000`，以模組設定為準）。
4. 開啟自製 App（MIT App Inventor）或藍牙 Terminal App 連接 HC-05，即可傳送指令並接收振動等級。
5. 開啟 Arduino 序列監控視窗（9600）可觀察振動計數與等級除錯訊息。

## 專案結構

```
arduino-remote-vibration-alarm/
├── README.md
├── src/
│   └── Remote_Vibration_System/
│       └── Remote_Vibration_System.ino   # 最終整合版程式（V1_01）
├── examples/                             # 開發過程的階段測試程式
│   ├── vibration_5level/                 # 五級振動＋LED＋蜂鳴器（無藍牙）
│   └── bluetooth_led/                    # 藍牙控制 LED 基礎測試（兩種版本）
├── docs/                                 # 專題報告、簡報與測試紀錄
└── images/                               # 硬體照片、App 截圖、腳位與指令圖
```

## 文件

- [專題報告（PDF）](docs/project-report.pdf)
- [系統整合測試紀錄](docs/system-test-record.docx)
- [藍牙 LED 基礎控制測試紀錄](docs/bluetooth-led-test-record.docx)
- [專題簡報](docs/presentation.pptx)

測試影片未放入 repo（檔案較大），建議上傳 YouTube 或 GitHub Release 後在此補上連結。

## 開發歷程

1. **五級振動測試**：先完成 SW-420 計數、五級 LED 顯示與第五級蜂鳴器警報（`examples/vibration_5level/`）。
2. **藍牙基礎測試**：確認手機可透過 HC-05 傳送指令控制 LED（`examples/bluetooth_led/`）。
3. **系統整合**：合併自動／手動雙模式、定時警報與冷卻、LED 循序點亮、等級回傳手機 App（`src/`）。
