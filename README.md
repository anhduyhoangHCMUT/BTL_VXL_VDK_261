# Hệ thống Đèn Giao Thông 2 Tuyến Đường (CO3009)

Bài tập lớn môn **Vi Xử Lý – Vi Điều Khiển (CO3009)** — Khoa Khoa học & Kỹ thuật Máy tính, Trường Đại học Bách Khoa – ĐHQG TP.HCM.

- **Nền tảng phần cứng:** XNUCLEO-F103RB (`STM32F103RBTx`, ARM Cortex-M3, 8 MHz HSI) + Grove Shield
- **Công cụ phát triển:** STM32CubeIDE / ARM GCC (`arm-none-eabi-gcc`)

---

## 1. Mô tả dự án

Hệ thống điều khiển **ngã tư đèn giao thông 2 tuyến đường** theo kiến trúc phân lớp 4 tầng: **Phần cứng → Driver/Module phụ trợ → Cooperative Scheduler $O(1)$ → Máy trạng thái FSM**.

### Điểm nổi bật kỹ thuật
- **Cooperative Scheduler $O(1)$** (`scheduler.h/.c`): Sử dụng mảng tĩnh sắp xếp theo độ trễ tương đối (Delta Queue, `SCH_MAX_TASKS = 40`), bảo vệ vùng găng bằng `PRIMASK`, hàm `SCH_Update()` trong ngắt `TIM2` (`10 ms`) đạt độ phức tạp **$O(1)$**, hỗ trợ **one-shot task** (`Period = 0`).
- **Không dùng `HAL_Delay()` trong vòng lặp chính hay task**: Mọi độ trễ và định thời chạy qua `software_timer` (`10 ms`) và Scheduler.
- **Tách biệt phần cứng tuyệt đối**: Các file máy trạng thái (`fsm_automatic.c`, `fsm_manual.c`, `fsm_tuning.c`) **không chứa bất kỳ lời gọi `HAL_*` nào**.
- **An toàn giao thông**: Không bao giờ bật đèn Xanh đồng thời trên cả 2 tuyến; chuyển Auto → Manual giữ nguyên pha hiện tại (kể cả pha Vàng); reset Manual từ `RED1_GREEN2` đi qua pha đệm Vàng `2 s` (`SAFE_TRANSITION`); cấu hình thời gian bắt buộc thỏa mãn $R > Y$, $R > G$ và $R = Y + G$.
- **Hiển thị nhiệt độ & độ ẩm (DHT20 + LCD 16×2 I2C)**: Đọc cảm biến DHT20 kiểu non-blocking 2 bước chu kỳ `1 s` (kiểm tra CRC-8, tính fixed-point ×10) và cập nhật lên LCD 16×2 qua chung bus `I2C1`.

### Sơ đồ kết nối phần cứng

| Thiết bị | Chân Grove / Arduino | Chân STM32 | Chế độ | Ghi chú |
| :--- | :---: | :---: | :--- | :--- |
| Đèn giao thông 1 (`L1`) | `D3`, `D4` | `PB3`, `PB5` | Output PP | `A = PB5 (TL1_B)`, `B = PB3 (TL1_A)` |
| Đèn giao thông 2 (`L2`) | `D5`, `D6` | `PB4`, `PB10` | Output PP | `A = PB10 (TL2_B)`, `B = PB4 (TL2_A)` |
| Nút nhấn 1 (`BTN_MODE`) | `D7` | `PA8` | Input | Chuyển chế độ / Hủy Config |
| Nút nhấn 2 (`BTN_INC`) | `D8` | `PA9` | Input | Pha kế tiếp (Manual) / Tăng (Config) |
| Nút nhấn 3 (`BTN_DEC`) | `D9` | `PC7` | Input | Pha trước đó (Manual) / Giảm (Config) |
| Nút nhấn 4 (`BTN_SET`) | `D10` | `PB6` | Input | Đổi trang LCD / Reset an toàn / Xác nhận |
| LED & nút onboard | – | `PA5`, `PC9`, `PC13` | Output / Input | `LED_PA5` sáng sau 1.5 s báo sẵn sàng |
| LCD 16×2 & DHT20 | Khe `I2C` | `PB8` (SCL), `PB9` (SDA) | `I2C1` (100 kHz) | LCD: **`0x21`** (`0x42`), DHT20: **`0x38`** (`0x70`) |
| Nạp & Debug | ST-LINK | `PA13`, `PA14` | Serial Wire | Bắt buộc bật `SYS → Serial Wire` |

*(Bảng chân trị đèn giao thông: `00 = OFF`, `01 = GREEN`, `10 = YELLOW`, `11 = RED`.)*

---

## 2. Cấu trúc thư mục

```text
BTL_VXL_VDK_261/
├── README.md                              # Tài liệu tổng quan, build/nạp và vận hành
├── .gitignore
└── traffic_light_asgmt/                   # Project STM32CubeIDE
    ├── traffic_light.ioc                  # Cấu hình MCU, GPIO, I2C1, TIM2 (10 ms)
    ├── STM32F103RBTX_FLASH.ld             # Linker script cho STM32F103RB
    ├── Drivers/                           # STM32F1xx HAL Driver & CMSIS
    └── Core/
        ├── Inc/
        │   ├── main.h                     # Định nghĩa chân GPIO & prototype hệ thống
        │   ├── global.h                   # Kiểu dữ liệu & biến dùng chung (HAL-free)
        │   ├── scheduler.h                # API bộ lập lịch hợp tác O(1)
        │   ├── software_timer.h           # API 4 kênh bộ định thời phần mềm (10 ms)
        │   ├── button.h                   # API 4 nút nhấn (debounce, hold, combo)
        │   ├── traffic_light.h            # API điều khiển 2 tuyến đèn giao thông
        │   ├── dht20.h                    # API đọc cảm biến DHT20 (I2C1 - 0x38)
        │   ├── lcd.h                      # API màn hình LCD 16x2 I2C (0x21)
        │   ├── fsm_automatic.h            # FSM chuyển chế độ & chế độ Tự động
        │   ├── fsm_manual.h               # FSM chế độ Bằng tay
        │   └── fsm_tuning.h               # FSM chế độ Chỉnh thời gian
        └── Src/
            ├── main.c                     # Khởi tạo ngoại vi, đăng ký task, while(1)
            ├── global.c                   # Khởi tạo giá trị mặc định (R=8s, Y=3s, G=5s)
            ├── scheduler.c                # Cài đặt Delta Queue O(1) & one-shot task
            ├── software_timer.c           # Cài đặt timerRun / setTimer / clearTimer
            ├── button.c                   # Sub-FSM chống dội 30 ms, giữ 500 ms, lặp 200 ms
            ├── traffic_light.c            # Điều khiển GPIO cho 2 module đèn
            ├── dht20.c                    # Driver DHT20 non-blocking 2 bước + CRC-8
            ├── lcd.c                      # Driver PCF8574 4-bit cho LCD 16x2
            ├── fsm_automatic.c            # Logic chế độ Tự động & hiển thị LCD Auto/DHT20
            ├── fsm_manual.c               # Logic chế độ Bằng tay & pha đệm an toàn 2 s
            ├── fsm_tuning.c               # Logic chế độ Chỉnh thời gian, blink 1 Hz & validate
            ├── stm32f1xx_hal_msp.c        # MSP init (I2C1 remap PB8/PB9, TIM2 NVIC, NOJTAG)
            └── stm32f1xx_it.c             # Trình phục vụ ngắt (SysTick, TIM2_IRQHandler)
```

---

## 3. Cách build và nạp chương trình

### Cách 1: Dùng STM32CubeIDE (khuyến nghị)
1. Clone mã nguồn:
   ```bash
   git clone https://github.com/anhduyhoangHCMUT/BTL_VXL_VDK_261.git
   ```
2. Mở **STM32CubeIDE** → `File → Open Projects from File System...` → chọn thư mục `traffic_light_asgmt`.
3. Kiểm tra `traffic_light.ioc`:
   - MCU: `STM32F103RBTx`, clock HSI `8 MHz`.
   - `SYS → Debug`: `Serial Wire` (`PA13`/`PA14`).
   - `TIM2`: `PSC = 7999`, `ARR = 9` (tick `10 ms`), bật `TIM2 global interrupt`.
   - `I2C1`: `100 kHz`, remap `PB8 (SCL)` / `PB9 (SDA)`.
4. Biên dịch: `Project → Build Project` (`Ctrl + B`) để tạo `Debug/traffic_light.elf`.
5. Kết nối mạch **XNUCLEO-F103RB** qua cổng USB ST-LINK và bấm **Run** (`F11` / `Ctrl + F11`) để nạp.

### Cách 2: Nạp nhanh bằng STM32CubeProgrammer CLI
```bash
STM32_Programmer_CLI -c port=SWD -w traffic_light_asgmt/Debug/traffic_light.elf -v -rst
```

---

## 4. Cách vận hành

### 4.1 Khởi động hệ thống (0 → 1.5 s)
1. Không nhấn giữ nút nào trong lúc cắm nguồn hoặc bấm **Reset** để `button_init()` tự nhận đúng mức nghỉ của 4 nút nhấn (hỗ trợ cả module active-LOW và active-HIGH).
2. Trong `1.5 s` đầu, LCD hiển thị màn hình chào:
   ```text
   TRAFFIC LIGHT   
   CO3009 - READY  
   ```
3. Sau đúng `1.5 s`, one-shot task `startup_complete_task` (`Period = 0`) chạy 1 lần: bật sáng **`LED_PA5`**, xóa cờ nút nhấn thừa và tự động chạy **Chế độ Tự động (`MODE_NORMAL`)**.

### 4.2 Bảng chức năng nút nhấn theo từng chế độ

| Nút nhấn | Chế độ Tự động (`MODE_NORMAL`) | Chế độ Bằng tay (`MODE_MANUAL`) | Chế độ Chỉnh thời gian (`MODE_CONFIG`) |
| :--- | :--- | :--- | :--- |
| **`BTN_1` (`D7` – `PA8`)** | Sang `MODE_MANUAL` *(giữ nguyên pha hiện tại kể cả Vàng)* | Sang `MODE_CONFIG` *(bắt đầu ở `SET_RED`)* | Hủy chỉnh sửa *(giữ `g_time_cfg` cũ)* → về `MODE_NORMAL` |
| **`BTN_2` (`D8` – `PA9`)** | – | Chuyển pha kế tiếp (`G1-R2 → Y1-R2 → R1-G2 → R1-Y2`) | Tăng `+1 s` (`1..99`); **nhấn giữ ≥ `0.5 s` tăng liên tục** mỗi `200 ms` |
| **`BTN_3` (`D9` – `PC7`)** | – | Chuyển pha trước đó (`G1-R2 → R1-Y2 → R1-G2 → Y1-R2`) | Giảm `-1 s` (`99..1`); **nhấn giữ ≥ `0.5 s` giảm liên tục** mỗi `200 ms` |
| **`BTN_2 + BTN_3` (giữ cùng lúc)** | – | – | **Nhấn giữ đồng thời ≥ `0.5 s` → đặt nhanh về `1 s`** *(có khóa chống nhảy khi nhả lệch tay)* |
| **`BTN_4` (`D10` – `PB6`)** | Đổi trang LCD: Đếm ngược ↔ DHT20 chi tiết | Đưa về `GREEN1_RED2` an toàn *(qua pha đệm Vàng `2 s` nếu `L2` đang Xanh)* | Chuyển mục `RED → YELLOW → GREEN`; tại `GREEN` kiểm tra & lưu; tại `INVALID` khôi phục bản nháp để chỉnh lại |

### 4.3 Chi tiết hoạt động từng chế độ
- **Chế độ Tự động (`MODE_NORMAL`):** Chu kỳ mặc định **Đỏ `8 s` – Vàng `3 s` – Xanh `5 s`**, LCD hiển thị đếm ngược từng giây và nhiệt độ/độ ẩm (`AUTO 28.5C 65%` / `L1:G05   L2:R08`). Nhấn `BTN_4` để xem trang DHT20 chi tiết (`TEMP` / `HUMI`).
- **Chế độ Bằng tay (`MODE_MANUAL`):** Tạm dừng đếm ngược tự động, hiển thị `MODE: MANUAL` / `L1:GRN   L2:RED`. Khi đang ở `RED1_GREEN2` mà nhấn `BTN_4`, mạch chuyển sang `SAFE_TRANSITION` (`MANUAL SAFE...`, `L1: Đỏ – L2: Vàng` trong `2 s`) rồi mới bật `L1: Xanh`.
- **Chế độ Chỉnh thời gian (`MODE_CONFIG`):** Nhấp nháy đèn màu đang chỉnh ở tần số **`1 Hz`** (`500 ms` sáng / `500 ms` tắt). Khi nhấn `BTN_4` tại `SET_GREEN`, hệ thống kiểm tra $R > Y$, $R > G$, $R = Y + G$:
  - **Hợp lệ:** Lưu cấu hình mới và chạy lại `MODE_NORMAL` từ `GREEN1_RED2`.
  - **Không hợp lệ:** Không ghi đè cấu hình cũ, nháy Đỏ cảnh báo `1 Hz` và báo lỗi cụ thể trên LCD (`RED <= YELLOW`, `RED <= GREEN` hoặc `R != Y + G`).

### 4.4 Xử lý sự cố thường gặp
- **LCD hiện 1 hàng 16 ô vuông:** Rút và cắm lại cáp USB để cấp nguồn sạch cho LCD; đảm bảo địa chỉ `SLAVE_ADDRESS_LCD = (0x21U << 1)` trong `lcd.h` và công tắc nguồn Grove Shield ở `5V`.
- **LCD hiện 2 hàng ô vuông đậm:** Vặn giảm nhẹ biến trở xanh chỉnh độ tương phản ở mặt sau module PCF8574.
- **Dòng 1 hiện `AUTO --.-C --%`:** Kiểm tra dây cắm cảm biến DHT20 vào khe I2C trên Shield rồi bấm Reset.
