# Salesians 120th Anniversary - 43,800 Push-ups Challenge

慈幼中學120週年掌上壓挑戰系統

## 系統組成

1. **ESP32 裝置** (project3.ino) - 掌上壓計數器
2. **Google Apps Script** (Code.gs) - 雲端後端
3. **網頁儀表板** (Dashboard.html) - 即時數據圖表

---

## 📱 ESP32 裝置設置

### 硬件連接

- **按鍵1 (胸口)**: GPIO 32 - 做掌上壓向下時按
- **按鍵2 (背部)**: GPIO 25 - 做掌上壓向上時按
- **按鍵3 (上傳)**: GPIO 12 - 完成挑戰後上傳數據
- **OLED顯示屏**: SDA=GPIO 21, SCL=GPIO 22

### 軟件設置

1. 安裝 Arduino IDE 庫:
   - Adafruit GFX Library
   - Adafruit SSD1306

2. 修改代碼中的設定:
   ```cpp
   const char* ssid = "YOUR_WIFI_SSID";          // WiFi名稱
   const char* password = "YOUR_WIFI_PASSWORD";  // WiFi密碼
   const char* scriptUrl = "YOUR_SCRIPT_URL";    // Google Apps Script 網址
   const char* deviceId = "Device1";             // 裝置編號
   ```

3. 上傳到ESP32

### 使用方法

1. **做掌上壓**:
   - 向下時按胸口按鍵
   - 向上時按背部按鍵
   - OLED顯示完成次數

2. **上傳數據**:
   - 完成挑戰後按上傳按鍵
   - 數據發送到雲端

---

## ☁️ Google Apps Script 設置

### 步驟

1. **創建Google Sheets**:
   - 打開 https://sheets.google.com
   - 新建空白試算表
   - 命名為 "Salesians Push-up Challenge"

2. **添加Apps Script**:
   - 點擊 `Extensions` > `Apps Script`
   - 刪除默認代碼
   - 複製 `Code.gs` 的內容並粘貼
   - 點擊 `File` > `New` > `HTML file`
   - 命名為 "Dashboard"
   - 複製 `Dashboard.html` 的內容並粘貼
   - 保存全部文件

3. **部署Web應用**:
   - 點擊 `Deploy` > `New deployment`
   - 選擇 `Web app`
   - 設定:
     - Execute as: **Me**
     - Who has access: **Anyone**
   - 點擊 `Deploy`
   - 複製 **Web app URL**

4. **更新ESP32代碼**:
   - 將Web app URL 粘貼到ESP32代碼的 `scriptUrl` 變量

---

## 📊 網頁儀表板 (Bonus Level 3)

### 訪問方法

在瀏覽器打開:
```
YOUR_WEB_APP_URL?view=dashboard
```

### 功能

- **即時折線圖**: 顯示累計掌上壓次數
- **目標線**: 紅色虛線標示43,800目標
- **統計卡片**: 
  - 總完成次數
  - 目標數量
  - 完成百分比
  - 剩餘數量
- **進度條**: 視覺化進度
- **自動刷新**: 每30秒更新一次

---

## 🎯 使用流程

### 單個裝置流程

1. 開機後連接WiFi
2. OLED顯示準備就緒
3. 學生做掌上壓:
   - 向下 → 按胸口按鍵
   - 向上 → 按背部按鍵
   - 計數 +1
4. 完成後按上傳按鍵
5. 數據上傳到雲端

### 多裝置協作

- 每個裝置有唯一ID (`Device1`, `Device2`...)
- 所有裝置數據匯總到同一個Google Sheets
- 儀表板顯示全校總進度

---

## 📈 數據結構

### Google Sheets 表格

| Timestamp | Device | Count |
|-----------|--------|-------|
| 2025-12-04 10:30:00 | Device1 | 25 |
| 2025-12-04 10:35:00 | Device2 | 30 |
| 2025-12-04 10:40:00 | Device1 | 15 |

### API響應

```json
{
  "success": true,
  "device": "Device1",
  "count": 25,
  "totalCount": 1250,
  "target": 43800,
  "progress": "2.85%"
}
```

---

## 🔧 故障排除

### ESP32無法連接WiFi
- 檢查SSID和密碼
- 確認WiFi信號強度
- 重啟ESP32

### 上傳失敗
- 檢查scriptUrl是否正確
- 確認Google Apps Script已部署
- 檢查WiFi連接

### OLED不顯示
- 檢查I2C連接 (SDA=21, SCL=22)
- 確認OLED地址為0x3C
- 重新上傳代碼

### 按鍵不響應
- 檢查按鍵接線
- 確認按鍵連接到正確的GPIO
- 測試按鍵是否損壞

---

## 📝 技術細節

### 按鍵邏輯

```
1. 按下胸口按鍵 → 進入等待狀態
2. 按下背部按鍵 → 計數+1，重置狀態
3. 防抖動: 50ms
```

### 數據上傳

- 使用HTTP GET請求
- 超時設定: 15秒
- 參數: device, count

### 圖表更新

- Chart.js 繪製折線圖
- 自動刷新: 30秒
- 目標線: 虛線顯示

---

## 🎓 教學用途

此項目適合:
- Arduino/ESP32 編程教學
- IoT物聯網實作
- Web開發與數據可視化
- 團隊協作與項目管理

---

## 📞 支援

如有問題，請檢查:
1. Serial Monitor 輸出 (115200 baud)
2. Google Apps Script 日誌
3. 網頁控制台錯誤信息

---

## 🏆 挑戰目標

**43,800次掌上壓 = 120年 × 365日**

加油！Salesians，我們能做到！💪
