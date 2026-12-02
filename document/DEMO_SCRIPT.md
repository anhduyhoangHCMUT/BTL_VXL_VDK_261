# Kịch Bản & Hướng Dẫn Demo Thực Tế (CO3009)

Tài liệu cầm tay dùng trực tiếp khi demo trên mạch **XNUCLEO-F103RB + Grove Shield** trước giảng viên (thời lượng dự kiến: **4–5 phút**, bao phủ toàn bộ 6 tiêu chí chấm điểm).

---

## 0. Checklist chuẩn bị trước khi vào bàn demo (1 phút)

- [ ] **Cắm đủ 6 module lên Grove Shield:**
  - Đèn Tuyến 1 (L1): khe **D3 – D4** (`PB3`, `PB5`)
  - Đèn Tuyến 2 (L2): khe **D5 – D6** (`PB4`, `PB10`)
  - Nút nhấn 1–2: khe **D7 – D8** (`BTN_1` = D7, `BTN_2` = D8)
  - Nút nhấn 3–4: khe **D9 – D10** (`BTN_3` = D9, `BTN_4` = D10)
  - LCD 16×2 & DHT20: cắm vào **2 khe I2C (màu đỏ)**
- [ ] **Nguồn & nạp code:** Công tắc Grove đặt mức **5V** (cho LCD sáng rõ), nạp sẵn firmware mới nhất từ STM32CubeIDE (`Ctrl + B` → `Run`).
- [ ] **Mở sẵn 3 file code trên màn hình laptop** để giảng viên hỏi là chỉ ngay: `scheduler.c` (`SCH_Update`), `main.c` (`SCH_Add_Task` + one-shot), và `fsm_automatic.c` (chứng minh 0 lệnh `HAL_*`).

### Bảng nhớ nhanh 4 nút khi đứng demo

| Nút | Khe | Tự động (`MODE_NORMAL`) | Bằng tay (`MODE_MANUAL`) | Chỉnh giờ (`MODE_CONFIG`) |
| --- | --- | --- | --- | --- |
| **`BTN_1`** | **D7** | Sang Bằng tay | Sang Chỉnh giờ | **Hủy**, về Tự động |
| **`BTN_2`** | **D8** | *(không dùng)* | Pha kế tiếp (thuận) | Tăng `+1s` *(giữ 0.5 s về `1s`, giữ tiếp tự tăng)* |
| **`BTN_3`** | **D9** | *(không dùng)* | Pha trước đó (ngược) | Giảm `-1s` *(giữ 0.5 s về `1s`, giữ tiếp tự giảm)* |
| **`BTN_4`** | **D10** | Đổi trang LCD (Đếm ngược ↔ DHT20) | Reset an toàn về `GREEN1_RED2` | Chuyển `RED → YELLOW → GREEN` / Xác nhận Lưu / Chỉnh lại khi lỗi |

---

## 1. Kịch bản Demo 4 màn (4–5 phút)

### Màn 1 (30 giây) – Khởi động & Chứng minh One-Shot Task (`Period = 0`)
1. **Thao tác:** Bấm nút **Reset (màu đen)** trên board XNUCLEO.
2. **Quan sát:**
   - Trong `1.5 s` đầu: LCD hiện `TRAFFIC LIGHT / CO3009 - READY`, `LED_PA5` tắt.
   - Đúng mốc `1.5 s`: `LED_PA5` bật sáng, LCD chuyển sang `AUTO 25.3C 60% / L1:G05   L2:R08`, đèn L1 bật **Xanh**, L2 bật **Đỏ**.
3. **Câu trình bày ngắn:**
   > *"Khi khởi động, hệ thống đăng ký one-shot task `startup_complete_task` với `Delay = 1500 ms, Period = 0`. Sau 1.5 giây, task chạy đúng 1 lần để bật `LED_PA5`, kích hoạt các task FSM rồi tự xóa khỏi scheduler."*

---

### Màn 2 (45 giây) – Chế độ Tự động (`MODE_NORMAL`) & Cảm biến DHT20
1. **Thao tác:** Để mạch chạy hết 1 chu kỳ mặc định `16 s` (`Đỏ = 8s, Vàng = 3s, Xanh = 5s`).
   - **Quan sát:** 4 pha luân phiên đúng thứ tự: `GREEN1_RED2 (5s)` → `YELLOW1_RED2 (3s)` → `RED1_GREEN2 (5s)` → `RED1_YELLOW2 (3s)`, LCD đếm ngược chính xác từng giây.
2. **Thao tác:** Nhấn **`BTN_4` (D10)** để chuyển sang trang DHT20 chi tiết (`TEMP: XX.X C` / `HUMI: XX.X %RH`), hà hơi nhẹ vào cảm biến DHT20 chờ 2–3 giây để giảng viên thấy độ ẩm tăng trực tiếp. Nhấn **`BTN_4` (D10)** lần nữa để quay lại trang đếm ngược.
3. **Câu trình bày ngắn:**
   > *"DHT20 được đọc kiểu 2 bước non-blocking mỗi 1 giây, có kiểm tra CRC-8 và chuyển đổi số nguyên fixed-point ×10, không dùng `HAL_Delay` nên không làm lệch nhịp đèn."*

---

### Màn 3 (60 giây) – Chế độ Bằng tay (`MODE_MANUAL`) & 2 tình huống biên an toàn
1. **Tình huống biên 1 – Chuyển chế độ đúng lúc đèn đang Vàng:**
   - **Thao tác:** Canh đúng lúc đèn đang ở pha **Vàng** (`YELLOW1_RED2` hoặc `RED1_YELLOW2`), bấm **`BTN_1` (D7)**.
   - **Quan sát:** LCD hiện `MODE: MANUAL / L1:YEL   L2:RED` (hoặc `L1:RED   L2:YEL`), đèn **giữ nguyên pha Vàng**, không nhảy đột ngột sang Xanh.
2. **Chuyển pha thuận / ngược:**
   - **Thao tác:** Bấm **`BTN_2` (D8)** vài lần (thuận chiều), sau đó bấm **`BTN_3` (D9)** (ngược chiều).
   - **Quan sát:** Muốn đổi chiều xanh luôn phải đi qua pha Vàng trung gian.
3. **Tình huống biên 2 – Reset an toàn qua pha đệm Vàng (`SAFE_TRANSITION`):**
   - **Thao tác:** Chuyển đèn tới `RED1_GREEN2` (`L1: Đỏ, L2: Xanh`), rồi bấm **`BTN_4` (D10)**.
   - **Quan sát:** LCD hiện `MANUAL SAFE... / L1:RED   L2:YEL`, Tuyến 2 bật **Vàng 2 giây** trước khi tự động chuyển sang `GREEN1_RED2` (`L1: Xanh, L2: Đỏ`).
4. **Câu trình bày ngắn:**
   > *"Khi chuyển từ Auto sang Manual lúc đèn Vàng, `INIT` kế thừa đúng màu hiện tại. Khi reset nhanh từ L2 Xanh về L1 Xanh, hệ thống ép đi qua trạng thái đệm `SAFE_TRANSITION` 2 giây Vàng để đảm bảo an toàn."*

---

### Màn 4 (90 giây) – Chế độ Chỉnh thời gian (`MODE_CONFIG`) & Kiểm tra ràng buộc
1. **Vào chế độ chỉnh giờ:**
   - **Thao tác:** Từ `MODE_MANUAL`, bấm **`BTN_1` (D7)**.
   - **Quan sát:** LCD hiện `CONFIG RED / TIME = 08s`; hai tuyến nhấp nháy đèn **Đỏ** ở tần số `1 Hz` (`500 ms` sáng / `500 ms` tắt).
2. **Test nhấn giữ & nhập thời gian KHÔNG hợp lệ (`R != Y + G`):**
   - **Thao tác:** Bấm **`BTN_2` (D8)** tăng `RED` lên `10s` *(có thể giữ 0.5 s để demo đặt về `1s` và tự tăng mỗi `200 ms`)*.
   - Bấm **`BTN_4` (D10)** sang `SET_YELLOW` (nhấp nháy Vàng, giữ `03s`) → bấm **`BTN_4` (D10)** sang `SET_GREEN` (nhấp nháy Xanh, giữ `05s`) → bấm **`BTN_4` (D10)** để xác nhận.
   - **Quan sát:** LCD báo **`CONFIG ERR / R != Y + G`**, đèn nhấp nháy Đỏ cảnh báo, cấu hình cũ `8/3/5s` không bị ghi đè.
   - Bấm **`BTN_4` (D10)** → hệ thống khôi phục bản nháp về `8/3/5s` và quay lại `SET_RED`.
3. **Test hủy giữa chừng:**
   - **Thao tác:** Tăng `RED` lên `12s`, sau đó bấm **`BTN_1` (D7)**.
   - **Quan sát:** Hệ thống hủy thay đổi và quay về `MODE_NORMAL` chạy đúng bộ cũ `8/3/5s`.
4. **Lưu cấu hình hợp lệ mới (`R=6, Y=2, G=4`):**
   - **Thao tác:** Bấm `BTN_1` (D7) 2 lần để vào lại `MODE_CONFIG`.
   - Dùng `BTN_3` (D9) giảm `RED` xuống `06s` → `BTN_4` → giảm `YELLOW` xuống `02s` → `BTN_4` → giảm `GREEN` xuống `04s` (`6 == 2 + 4`) → `BTN_4`.
   - **Quan sát:** Hệ thống lưu `g_time_cfg = {6, 2, 4}` và tự về `MODE_NORMAL`, bắt đầu đếm `L1:G04   L2:R06`.

---

## 2. Bộ câu hỏi vấn đáp thường gặp & Gợi ý trả lời nhanh

| STT | Câu hỏi giảng viên hay hỏi | Trả lời ngắn gọn, đúng trọng tâm |
| --- | --- | --- |
| 1 | **Làm sao `SCH_Update()` đạt $O(1)$?** | Danh sách task được sắp xếp sẵn theo `Delay` tương đối (Delta Queue) ngay lúc gọi `SCH_Add_Task()`. Trong ngắt `TIM2` (10 ms), `SCH_Update()` chỉ giảm `SCH_tasks_G[0].Delay` của phần tử đầu mảng nên độ phức tạp luôn là $O(1)$. |
| 2 | **Tại sao chọn Array thay vì Linked List?** | Mảng tĩnh (`SCH_MAX_TASKS = 40`) không dùng `malloc/free`, không phân mảnh RAM, tính tất định cao cho hệ nhúng; với số task nhỏ ($\le 10$), thời gian dịch mảng khi chèn trên Cortex-M3 là không đáng kể. |
| 3 | **One-shot task của nhóm dùng ở đâu?** | `startup_complete_task` (`Delay = 1500 ms, Period = 0`): chạy đúng 1 lần sau màn hình chào, bật `LED_PA5`, đăng ký `fsm_run`, `lcd_update`, `fsm_tuning_blink` rồi tự xóa trong `SCH_Dispatch_Tasks()`. |
| 4 | **Chứng minh FSM không phụ thuộc phần cứng?** | Toàn bộ `fsm_automatic.c`, `fsm_manual.c`, `fsm_tuning.c` có **0 lệnh `HAL_*`** và không include `main.h` hay `stm32f1xx_hal.h`; mọi thao tác đèn/nút/LCD đều đi qua API lớp phụ trợ (`traffic_set`, `isButtonPressed`, `lcd_*`). |
| 5 | **Nút nhấn chống dội như thế nào?** | Task `button_reading` quét mỗi `10 ms` theo Sub-FSM 4 trạng thái (`BTN_RELEASED → BTN_DEBOUNCE → BTN_PRESSED → BTN_HOLD`), yêu cầu 3 mẫu liên tiếp (`30 ms`) ổn định mới xác nhận nhấn, giữ `500 ms` kích long-press và lặp mỗi `200 ms`. |
| 6 | **Nếu đang demo mà lỏng dây LCD/DHT20 thì mạch có bị treo không?** | Không — timeout I2C trong `lcd.c` (`15 ms`) và `dht20.c` (`20 ms`) đều ngắn, và `dht20_read()` chạy non-blocking 2 bước, nên đèn giao thông vẫn chuyển pha bình thường. |
