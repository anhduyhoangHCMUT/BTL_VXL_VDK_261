# Hướng dẫn Lắp Mạch & Kịch Bản Demo Chuyển Trạng Thái Trên Mạch Thực Tế

Tài liệu hướng dẫn lắp ráp phần cứng trên **XNUCLEO-F103RB + Grove Shield** và kịch bản demo đầy đủ các chế độ/tình huống biên theo đúng mã nguồn hiện tại trên nhánh `feature/fsm` (commit `471a964`).

---

## 1. Kiểm tra mã nguồn so với yêu cầu đề bài (`ThongBao_BTL_CO3009.pdf`)

| Tiêu chí | Trạng thái | Ghi chú kiểm tra thực tế trên code |
| --- | --- | --- |
| Chip `STM32F103RBTx` + `SYS → Debug = Serial Wire` | ✅ Đạt | `PA13/PA14 = Serial_Wire`, `TIM2` tick `10 ms` (`PSC=7999, ARR=9`), `I2C1` (`PB8/PB9`) |
| Scheduler $O(1)$ đủ 5 hàm + hỗ trợ one-shot | ✅ Đạt | `SCH_Update()` chỉ xử lý `SCH_tasks_G[0]`; `SCH_Dispatch_Tasks()` tự xóa task khi `Period == 0` |
| Không dùng `HAL_Delay` trong `while(1)` và các task | ✅ Đạt | `HAL_Delay` chỉ gọi trong `lcd_init()` và `dht20_init()` trước `while(1)` |
| Không có lệnh `HAL_*` trong các file `fsm_*.c` | ✅ Đạt | 0 lệnh `HAL_` trong `fsm_automatic.c`, `fsm_manual.c`, `fsm_tuning.c` |
| Đủ 3 chế độ (Tự động, Bằng tay, Chỉnh thời gian) + DHT20 + LCD | ✅ Đạt | Đầy đủ 4 pha Auto, 4 pha Manual + `MAN_SAFE_TRANSITION`, Tuning + kiểm tra 3 lỗi + blink 2 Hz |
| Biên dịch không lỗi / không cảnh báo | ✅ Đạt | `arm-none-eabi-gcc -Wall -Wextra` trên đủ 11 file `.c`: **0 lỗi, 0 cảnh báo** |
| Sắp xếp chân khớp 100% đề bài (`D3–D10`, `PA5/PC9/PC13`, `I2C1`) | ✅ Đạt | Đã cấu hình đầy đủ 4 nút Grove (`BTN_1..BTN_4` trên `D7–D10`), 2 đèn (`TL1_A/B`, `TL2_A/B` trên `D3–D6`) |
| One-shot task (`Period = 0`) chạy thực tế | ✅ Đạt | `startup_complete_task` chạy 1 lần sau 1.5s màn hình chào rồi tự xóa và kích hoạt 5 task FSM |

---

## 2. Hướng dẫn lắp mạch phần cứng (XNUCLEO-F103RB + Grove Shield)

### 2.1 Bảng cắm dây chi tiết (khớp 100% đề bài & mã nguồn)

Gắn mạch mở rộng **Grove Shield** chồng khít lên hàng chân Arduino của **XNUCLEO-F103RB**, sau đó cắm các module theo bảng sau:

| STT | Thiết bị | Vị trí cắm trên Grove Shield / Board | Chân STM32 | Nhãn trong `.ioc` / code | Chức năng khi chạy |
| --- | --- | --- | --- | --- | --- |
| 1 | **Module đèn giao thông 1** (Tuyến 1) | Khe **D3 – D4** | `PB3` (D3), `PB5` (D4) | `TL1_A`, `TL1_B` | Đèn Tuyến 1 (L1) |
| 2 | **Module đèn giao thông 2** (Tuyến 2) | Khe **D5 – D6** | `PB4` (D5), `PB10` (D6) | `TL2_A`, `TL2_B` | Đèn Tuyến 2 (L2) |
| 3 | **Module nút nhấn 1** (2 nút) | Khe **D7 – D8** | `PA8` (D7), `PA9` (D8) | `BTN_1` (`BTN_MODE`), `BTN_2` (`BTN_INC`) | **BTN_1 (D7):** Đổi chế độ / Hủy<br>**BTN_2 (D8):** Next pha / Tăng `+1s` |
| 4 | **Module nút nhấn 2** (2 nút) | Khe **D9 – D10** | `PC7` (D9), `PB6` (D10) | `BTN_3` (`BTN_DEC`), `BTN_4` (`BTN_SET`) | **BTN_3 (D9):** Prev pha / Giảm `-1s`<br>**BTN_4 (D10):** Đổi trang LCD / Reset an toàn / Chọn mục & Lưu |
| 5 | **Màn hình LCD 16×2 I2C** | **Khe I2C (màu đỏ)** bất kỳ | `PB8` (SCL), `PB9` (SDA) | `I2C1` (`0x27 << 1`) | Hiển thị chế độ, đếm ngược, DHT20, lỗi |
| 6 | **Cảm biến DHT20** | **Khe I2C (màu đỏ)** còn lại | `PB8` (SCL), `PB9` (SDA) | `I2C1` (`0x38 << 1`) | Đo nhiệt độ & độ ẩm định kỳ |
| 7 | **LED & Nút có sẵn** | On-board XNUCLEO | `PA5`, `PC9`, `PC13` | `LED_PA5`, `LED_PC9`, `BTN_USER` | `LED_PA5` sáng báo hiệu one-shot khởi động xong |

### 2.2 Kiểm tra trước khi cấp nguồn & nạp code
1. Kiểm tra chân nguồn trên Grove Shield (công tắc gạt **3V3 / 5V** đặt ở mức phù hợp với LCD I2C — thường là **5V** để LCD sáng rõ, cảm biến DHT20 hỗ trợ 2.5–5.5V).
2. Cắm đúng chiều đầu nối 4 chân Grove (có ngàm chống cắm ngược).
3. Nối cáp USB vào cổng **ST-LINK** trên mạch XNUCLEO-F103RB.
4. Trong STM32CubeIDE: **Build (`Ctrl + B`)** → **Run (`F11` / Run)** để nạp chương trình.

---

## 3. Kịch bản Demo chuyển trạng thái trên mạch thực tế

Thực hiện lần lượt 4 phần sau khi demo trước giảng viên (tổng thời gian khoảng 3–4 phút):

### Phần A – Khởi động (One-Shot Task) & Chế độ Tự động (`MODE_NORMAL`)
1. **Nhấn nút Reset (đen) trên board:**
   - **Trong 1.5 giây đầu:** LCD hiện màn hình chào `TRAFFIC LIGHT / CO3009 - READY`.
   - **Sau 1.5 giây:** One-shot task `startup_complete_task` (`Period = 0`) chạy đúng 1 lần, bật sáng `LED_PA5`, tự xóa khỏi scheduler và kích hoạt hệ thống FSM.
   - **Quan sát đèn:** Tuyến 1 bật **Xanh**, Tuyến 2 bật **Đỏ** (`AUTO_GREEN1_RED2`).
   - **Quan sát LCD:**
     ```text
     AUTO 25.3C 60%  
     L1:G05   L2:R08 
     ```
2. **Đợi 1 chu kỳ đầy đủ (16 giây với cấu hình mặc định `R=8, Y=3, G=5`):**
   - `L1: Xanh (5s) / L2: Đỏ (8→3s)` → `L1: Vàng (3s) / L2: Đỏ (3s)` → `L1: Đỏ (8→3s) / L2: Xanh (5s)` → `L1: Đỏ (3s) / L2: Vàng (3s)` → lặp lại.
3. **Demo cảm biến DHT20:**
   - Nhấn **`BTN_4` (D10):** LCD chuyển sang màn hình chi tiết `TEMP: XX.X C` / `HUMI: XX.X %RH`.
   - Hà hơi nhẹ vào cảm biến DHT20, đợi 2–3 giây để thấy độ ẩm tăng lên trực tiếp trên LCD.
   - Nhấn **`BTN_4` (D10)** lần nữa để quay lại màn hình đếm ngược.

---

### Phần B – Chế độ Bằng tay (`MODE_MANUAL`) & Tình huống biên an toàn
1. **Tình huống biên 1 – Chuyển chế độ đúng lúc đèn đang Vàng:**
   - Đợi hệ thống vào pha **Vàng** (VD: `L1: Vàng, L2: Đỏ`), nhấn **`BTN_1` (D7)**.
   - **Kết quả:** LCD chuyển sang `MODE: MANUAL / L1:YEL   L2:RED`, đèn **giữ nguyên pha Vàng** (không nhảy đột ngột sang Xanh), bộ đếm thời gian tự động dừng hẳn.
2. **Chuyển pha thuận và ngược:**
   - Nhấn **`BTN_2` (D8)** nhiều lần: đèn chuyển theo vòng `G1-R2 → Y1-R2 → R1-G2 → R1-Y2 → G1-R2` (luôn đi qua Vàng trung gian).
   - Nhấn **`BTN_3` (D9)**: đèn chuyển theo chiều ngược lại.
3. **Tình huống biên 2 – Reset an toàn qua pha đệm Vàng (`MAN_SAFE_TRANSITION`):**
   - Chuyển tay đến pha `L1: Đỏ, L2: Xanh` (`MAN_RED1_GREEN2`).
   - Nhấn **`BTN_4` (D10)**:
     - **Kết quả:** LCD hiện `MANUAL SAFE... / L1:RED   L2:YEL`, Tuyến 2 chuyển **Vàng trong 2 giây**, sau đó mới tự động bật `L1: Xanh, L2: Đỏ` (`MAN_GREEN1_RED2`) — chứng minh không bao giờ 2 tuyến cùng Xanh hoặc chuyển gắt.

---

### Phần C – Chế độ Chỉnh thời gian (`MODE_CONFIG`) & Kiểm tra ràng buộc
1. **Vào chế độ chỉnh thời gian:**
   - Từ `MODE_MANUAL`, nhấn **`BTN_1` (D7)**.
   - **Kết quả:** LCD hiện `CONFIG RED / TIME = 08s`; cả 2 tuyến đèn nhấp nháy màu **Đỏ** ở tần số 2 Hz (`500 ms`).
2. **Tình huống biên 3 – Nhập thời gian không hợp lệ (`R != Y + G`):**
   - Nhấn **`BTN_2` (D8)** tăng `RED` lên `10s` (thử nhấn giữ ≥ 0.5s để đặt nhanh về `1s`, giữ tiếp tự tăng mỗi `200 ms`).
   - Nhấn **`BTN_4` (D10)** sang `CONFIG YELLOW` (đèn nhấp nháy **Vàng**), giữ `03s`.
   - Nhấn **`BTN_4` (D10)** sang `CONFIG GREEN` (đèn nhấp nháy **Xanh**), giữ `05s` (lúc này `10 != 3 + 5`).
   - Nhấn **`BTN_4` (D10)** để xác nhận:
     - **Kết quả:** LCD báo `CONFIG ERR / R != Y + G`, đèn nhấp nháy **Đỏ** cảnh báo, cấu hình cũ (`8/3/5s`) không bị ghi đè.
   - Nhấn **`BTN_4` (D10)** để khôi phục `preview = 8/3/5s` và quay lại `CONFIG RED`.
3. **Tình huống biên 4 – Hủy giữa chừng bằng `BTN_1`:**
   - Tăng `RED` lên `12s` rồi nhấn **`BTN_1` (D7)**.
   - **Kết quả:** Hủy thay đổi, quay về `MODE_NORMAL` chạy đúng bộ thời gian cũ `8/3/5s`.
4. **Lưu cấu hình hợp lệ mới:**
   - Nhấn `BTN_1` (D7) 2 lần (`AUTO → MANUAL → CONFIG`).
   - Chỉnh `RED = 06s` (dùng `BTN_3` D9 giảm), nhấn `BTN_4` → chỉnh `YELLOW = 02s`, nhấn `BTN_4` → chỉnh `GREEN = 04s` (`6 == 2 + 4`), nhấn `BTN_4`.
   - **Kết quả:** Hệ thống lưu `g_time_cfg = {6, 2, 4}` và tự động quay về `MODE_NORMAL`, bắt đầu đếm `L1:G04   L2:R06`.

---

## 4. Xử lý nhanh các sự cố thường gặp khi lắp mạch thật

| Hiện tượng trên mạch thật | Nguyên nhân & Cách sửa nhanh |
| --- | --- |
| **LCD sáng đèn nền nhưng không hiện chữ** | 1. Vặn biến trở xanh phía sau module LCD để chỉnh độ tương phản.<br>2. Địa chỉ LCD khác `0x27` → đổi `SLAVE_ADDRESS_LCD` trong `lcd.h` sang `(0x3FU << 1)`. |
| **Đèn giao thông hiển thị sai màu** | Đảo lại bảng chân lý `(A, B)` trong `write_signals()` của `traffic_light.c` theo kết quả test thực tế Bước 3.2. |
| **Nhấn nút không ăn hoặc tự kích liên tục** | Module nút nhấn là active-HIGH thay vì active-LOW → đổi `BUTTON_PRESSED_STATE` trong `button.c` từ `GPIO_PIN_RESET` sang `GPIO_PIN_SET`. |
| **LCD hiện `--.-C --%` mãi không đổi** | Kiểm tra dây cắm khe I2C đỏ của DHT20 (có thể lỏng dây hoặc cắm nhầm khe Digital). |
| **Nạp được 1 lần rồi không nạp lại được** | Kiểm tra `SYS → Debug = Serial Wire` trong `traffic_light.ioc`, giữ nút Reset khi bấm Run/Connect Under Reset. |
