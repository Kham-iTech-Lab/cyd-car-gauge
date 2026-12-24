# จอ CYD ทำสมาร์ทเกจในรถ อ่านค่าจาก OBD2 🚗📟

จอ CYD (ESP32 + จอสัมผัส 2.8 นิ้ว) ต่อบลูทูธกับหัว ELM327 ที่เสียบช่อง OBD2 แล้วโชว์ **รอบเครื่อง (เข็มเกจ)**, **ความเร็ว km/h** และ **อุณหภูมิน้ำหล่อเย็น**

จากคลิป **K iTech Review** (TikTok) · **Kham iTech Lab** (YouTube / Facebook)

> ⚠️ ตั้งค่าตอนจอดรถเท่านั้น ระหว่างขับห้ามกดจอ

## ของที่ใช้

| ชิ้น | หมายเหตุ |
|---|---|
| จอ CYD รุ่น ESP32-2432S028R | ตัวที่มีพอร์ต USB ข้างเดียว (Micro USB) |
| หัว ELM327 **บลูทูธธรรมดา (Classic)** | ❌ ไม่ใช่รุ่น BLE และไม่ใช่รุ่น Wi-Fi |
| สาย USB + หัวชาร์จในรถ 5V | เลี้ยงจอ |

**เลือกหัว ELM327 ยังไง:** ถ้าจับคู่กับมือถือ Android ได้ในหน้าบลูทูธปกติ (ใส่รหัส 1234 หรือ 0000) = ใช้ได้ ถ้าต้องเชื่อมผ่านแอปอย่างเดียว / iPhone เท่านั้น มักเป็น BLE ใช้กับโค้ดนี้ไม่ได้

## ขั้นที่ 1 — ลงบอร์ดและไลบรารี

1. Arduino IDE → Boards Manager → ติดตั้ง **esp32 by Espressif**
2. Library Manager ลง **TFT_eSPI** (Bodmer) และ **ELMduino** (PowerBroker2)

## ขั้นที่ 2 — ตั้งค่า TFT_eSPI ให้เข้ากับจอ CYD

เปิดไฟล์ `Arduino/libraries/TFT_eSPI/User_Setup.h` ลบของเดิมทิ้ง แล้ววางชุดนี้แทน

```cpp
#define ILI9341_2_DRIVER
#define TFT_WIDTH  240
#define TFT_HEIGHT 320
#define TFT_MISO 12
#define TFT_MOSI 13
#define TFT_SCLK 14
#define TFT_CS   15
#define TFT_DC    2
#define TFT_RST  -1
#define TFT_BL   21
#define TFT_BACKLIGHT_ON HIGH
#define USE_HSPI_PORT
#define LOAD_GLCD
#define LOAD_FONT2
#define LOAD_FONT4
#define LOAD_FONT6
#define LOAD_FONT7
#define SMOOTH_FONT
#define SPI_FREQUENCY  55000000
#define SPI_READ_FREQUENCY 20000000
```

ถ้าสีกลับด้าน (ดำเป็นขาว) ให้เพิ่ม `#define TFT_INVERSION_ON` ถ้าแดงสลับน้ำเงิน เพิ่ม `#define TFT_RGB_ORDER TFT_BGR`

ดูเพิ่มเติม: [ESP32-Cheap-Yellow-Display](https://github.com/witnessmenow/ESP32-Cheap-Yellow-Display)

## ขั้นที่ 3 — ใส่ชื่อหัว ELM327 แล้วอัปโหลด

1. เปิด `cyd_car_gauge/cyd_car_gauge.ino`
2. แก้ `OBD_NAME` ให้ตรงชื่อบลูทูธของหัว (ดูได้จากหน้าบลูทูธในมือถือ ส่วนใหญ่ชื่อ `OBDII`)
3. Tools → Board เลือก **ESP32 Dev Module**
4. Tools → Partition Scheme เลือก **Huge APP (3MB No OTA)** ← สำคัญ บลูทูธกินพื้นที่เยอะ
5. อัปโหลด เปิด Serial Monitor 115200 ดูสถานะได้

## ใช้งาน

1. เสียบหัว ELM327 ที่ช่อง OBD2 (ส่วนใหญ่อยู่ใต้คอนโซลฝั่งคนขับ)
2. บิดกุญแจ / สตาร์ตรถ
3. เสียบไฟจอ CYD รอขึ้น `OBD2 connected`

| บนจอ | ค่า |
|---|---|
| เข็มเกจซ้าย | รอบเครื่อง (เกิน 6000 เข็มเป็นสีแดง) |
| กล่องบนขวา | ความเร็ว km/h |
| กล่องล่างขวา | อุณหภูมิน้ำหล่อเย็น °C (เกิน 105 ตัวเลขเป็นสีแดง) |

ค่าในโค้ดที่ปรับได้: `RPM_MAX`, `RPM_RED`, `COOLANT_HOT`

## แก้ปัญหา

- **`Bluetooth: ELM327 not found`** — ชื่อไม่ตรง ลองเปิดมือถือดูชื่อ หรือใส่ MAC ใน `OBD_MAC` แล้วตั้ง `USE_MAC = true` · หัวอาจเป็น BLE
- **`ELM327 no reply`** — ยังไม่ได้บิดกุญแจ / รถบางรุ่นต้องสตาร์ตเครื่องก่อน
- **จอขาวหรือดำ** — ยังไม่ได้แก้ `User_Setup.h` ตามขั้นที่ 2
- **อัปโหลดแล้วขึ้น Sketch too big** — ยังไม่ได้เลือก Partition Scheme **Huge APP**
- รถที่ใช้ได้: รถเบนซินส่วนใหญ่ปี 2001 ขึ้นไป รถดีเซลส่วนใหญ่ปี 2004 ขึ้นไป (มาตรฐาน OBD2/EOBD) บางรุ่นอาจไม่ส่งบางค่า
