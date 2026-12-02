# BÁO CÁO BÀI TẬP LỚN

## MÔN: VI XỬ LÝ – VI ĐIỀU KHIỂN (CO3009)

**ĐỀ TÀI: HỆ THỐNG ĐÈN GIAO THÔNG 2 TUYẾN ĐƯỜNG TRÊN MẠCH XNUCLEO-F103RB**

- **Giảng viên hướng dẫn:** TS. Nguyễn Hòa Hưng
- **Lớp:** `[Điền lớp, ví dụ: L01]`
- **Nhóm:** `[Điền số nhóm]`
- **TP. Hồ Chí Minh, tháng 12 năm 2026**

### THÀNH VIÊN NHÓM

| STT | Họ và tên                  | MSSV       | Nhóm       | Nhiệm vụ phụ trách                                                                                                               | Đóng góp |
| --- | ----------------------------- | ---------- | ----------- | ------------------------------------------------------------------------------------------------------------------------------------ | ----------- |
| 1   | Hoàng Anh Duy                | 2310458    | `[Nhóm]` | Cấu hình `.ioc`, Scheduler $O(1)$, thiết kế & hiện thực FSM, tích hợp hệ thống & báo cáo                             | `[..]%`   |
| 2   | Cao Quang Đôn               | `[MSSV]` | `[Nhóm]` | Hiện thực module phần cứng (`traffic_light`, `lcd`, `dht20`, `button`, `software_timer`), kiểm thử mạch & báo cáo | `[..]%`   |
| 3   | `[Thành viên 3 nếu có]` | `[MSSV]` | `[Nhóm]` | `[Nhiệm vụ chính]`                                                                                                              | `[..]%`   |

### MÃ NGUỒN DỰ ÁN

| Hạng mục                       | Thông tin                                                                    |
| -------------------------------- | ----------------------------------------------------------------------------- |
| **Link GitHub dự án**    | https://github.com/anhduyhoangHCMUT/BTL_VXL_VDK_261                           |
| **Nhánh / Tag nộp bài** | `main` / `v1.0-final` *(cập nhật sau khi merge & tag)*                |
| **Commit hash cuối**      | `a20c6e9` *(cập nhật 7 ký tự đầu của commit cuối trên `main`)* |

---

# 1. Giới thiệu dự án

## 1.1 Tổng quan

Bài tập lớn hiện thực **Hệ thống điều khiển đèn giao thông cho ngã tư 2 tuyến đường** trên nền tảng phần cứng **XNUCLEO-F103RB** (vi điều khiển **STM32F103RBTx**, nhân ARM Cortex-M3) kết hợp mạch mở rộng chân chuẩn **Grove Shield**.

Các thiết bị ngoại vi sử dụng gồm:

- **02 module đèn giao thông** (mỗi module điều khiển bằng 2 chân GPIO cho 4 trạng thái: Đỏ, Vàng, Xanh, Tắt).
- **02 module nút nhấn** (tổng cộng 4 nút nhấn `BTN_1`–`BTN_4` cắm trên `D7–D10`).
- **01 cảm biến nhiệt độ – độ ẩm DHT20** và **01 màn hình LCD 16×2** giao tiếp chung qua bus **I2C1** (`PB8`/`PB9`).
- **LED và nút nhấn có sẵn trên board** (`PA5`, `PC9`, `PC13`) dùng kiểm thử và báo trạng thái khởi động.

Mục tiêu của dự án là xây dựng phần mềm nhúng theo **kiến trúc phân lớp rõ ràng**, vận hành hoàn toàn trên **bộ lập lịch hợp tác (Cooperative Scheduler) có độ phức tạp `SCH_Update` đạt $O(1)$**, không sử dụng `HAL_Delay` trong vòng lặp chính, đảm bảo an toàn giao thông tuyệt đối (không bao giờ bật đèn Xanh đồng thời trên cả 2 tuyến).

> **[Chèn ảnh chụp hệ thống phần cứng hoàn chỉnh của nhóm vào đây]**
> *Hình 1.1: Hệ thống phần cứng hoàn chỉnh*

---

## 1.2 Các chức năng của hệ thống

| STT | Chức năng                                                             | Mô tả                                                                                                                                                                                                                                                                                        | Thao tác / Nút nhấn                                                                                                                                                                                          |
| --- | ----------------------------------------------------------------------- | ---------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- | --------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| 1   | **Chế độ tự động** (`MODE_NORMAL`)                        | Hai tuyến đèn Đỏ – Xanh – Vàng luân phiên tự động theo chu kỳ `g_time_cfg` (mặc định: Đỏ `8s`, Vàng `3s`, Xanh `5s`). LCD hiển thị đếm ngược từng giây của 2 tuyến kèm nhiệt độ, độ ẩm.                                                           | Tự chạy sau màn hình chào `1.5s`; nhấn `BTN_1` (D7) để chuyển sang Bằng tay; nhấn `BTN_4` (D10) để đổi trang LCD.                                                                          |
| 2   | **Chế độ bằng tay** (`MODE_MANUAL`)                         | Cho phép người dùng chủ động chuyển trạng thái đèn 2 tuyến theo cả chiều thuận và chiều ngược (luôn đi qua pha Vàng trung gian để đảm bảo an toàn).                                                                                                               | `BTN_2` (D8): pha kế tiếp; `BTN_3` (D9): pha trước đó; `BTN_4` (D10): đưa về pha mặc định an toàn; `BTN_1` (D7): sang Chỉnh thời gian.                                                   |
| 3   | **Chế độ chỉnh thời gian** (`MODE_CONFIG`)                 | Chỉnh lần lượt thời gian đèn Đỏ → Vàng → Xanh trong khoảng `[1..99]` giây (hỗ trợ nhấn giữ). Hai tuyến nhấp nháy đèn màu đang chỉnh ở tần số 2 Hz (`500 ms`). Kiểm tra ràng buộc `R = Y + G` trước khi lưu; báo lỗi trên LCD nếu không hợp lệ. | `BTN_2` (D8): tăng `+1s` (nhấn giữ 0.5s về `1s`, giữ tiếp tự tăng); `BTN_3` (D9): giảm `-1s`; `BTN_4` (D10): sang mục kế / xác nhận lưu; `BTN_1` (D7): hủy chỉnh, về Tự động. |
| 4   | **Hiển thị nhiệt độ, độ ẩm** (DHT20 + LCD)                | Đọc cảm biến DHT20 qua I2C1 kiểu non-blocking 2 bước chu kỳ `1000 ms` (1 chu kỳ đo hoàn chỉnh mỗi `2 s`), kiểm tra CRC-8 và hiển thị dạng fixed-point ×10 (`25.3C`, `60.5%RH`).                                                                                     | Hiển thị tóm tắt trên dòng 1 ở `MODE_NORMAL`; nhấn `BTN_4` (D10) để chuyển sang trang xem chi tiết `TEMP` / `HUMI`.                                                                         |
| 5   | **Chức năng mở rộng** (One-shot startup & Pha đệm an toàn) | (1) Dùng **one-shot task** (`Period = 0`) hiển thị màn hình chào `TRAFFIC LIGHT / CO3009 - READY` trong `1.5s` rồi tự xóa và bật `LED_PA5` báo sẵn sàng. (2) Pha đệm Vàng 2s (`SAFE_TRANSITION`) khi reset tay từ `L2 = Xanh` về `L1 = Xanh`.           | Tự động chạy khi Reset board; nhấn `BTN_4` (D10) khi đang ở `RED1_GREEN2`.                                                                                                                           |

---

## 1.3 Sơ đồ khối hệ thống

Hệ thống được thiết kế theo **4 lớp độc lập** từ dưới lên: Lớp Phần cứng → Lớp Module phụ trợ/Driver (lớp duy nhất gọi `HAL_*` cùng `main.c`) → Lớp Scheduler $O(1)$ → Lớp Ứng dụng (các máy trạng thái FSM hoàn toàn độc lập với phần cứng).

![Hình 1.2: Sơ đồ khối hệ thống](./figures/hinh_1_2_system_architecture.png)

*Hình 1.2: Sơ đồ khối hệ thống*

---

# 2. Thiết kế dự án

## 2.1 Tổng quan các chế độ hoạt động

Hệ thống gồm **3 chế độ hoạt động chính**:

1. **Chế độ Tự động (`MODE_NORMAL`):** Hoạt động mặc định ngay sau khi hoàn tất màn hình chào khởi động `1.5 s` (do one-shot task `startup_complete_task` kích hoạt). Trạng thái khởi đầu luôn là `GREEN1_RED2` (Tuyến 1 **Xanh**, Tuyến 2 **Đỏ**) với bộ thời gian mặc định `Đỏ = 8s`, `Vàng = 3s`, `Xanh = 5s`.
2. **Chế độ Bằng tay (`MODE_MANUAL`):** Tạm dừng bộ đếm chuyển pha tự động, giữ nguyên màu đèn hiện tại và cho phép người vận hành chuyển pha đèn thủ công bằng nút nhấn.
3. **Chế độ Chỉnh thời gian (`MODE_CONFIG`):** Tạm dừng chu kỳ lưu thông, nhấp nháy màu đèn đang cấu hình ở tần số `1 Hz` (đảo trạng thái mỗi `500 ms`), cho phép chỉnh bộ giá trị tạm `g_time_preview` (Đỏ → Vàng → Xanh), kiểm tra tính hợp lệ rồi mới áp dụng vào `g_time_cfg`.

### Bảng phân công chức năng nút nhấn trong từng chế độ

| Nút nhấn                        | Chế độ tự động (`MODE_NORMAL`)                                                                              | Chế độ bằng tay (`MODE_MANUAL`)                                                              | Chế độ chỉnh thời gian (`MODE_CONFIG`)                                                                                            |
| --------------------------------- | ------------------------------------------------------------------------------------------------------------------- | -------------------------------------------------------------------------------------------------- | ---------------------------------------------------------------------------------------------------------------------------------------- |
| **Nút 1 (D7 – `PA8`)**  | Chuyển sang `MODE_MANUAL` (kế thừa pha đèn hiện tại)                                                       | Chuyển sang `MODE_CONFIG` (bắt đầu chỉnh `RED`)                                           | Hủy chỉnh sửa (giữ `g_time_cfg` cũ), quay về `MODE_NORMAL`                                                                     |
| **Nút 2 (D8 – `PA9`)**  | Không tác động                                                                                                  | Chuyển pha đèn kế tiếp theo chiều thuận (`G1-R2 → Y1-R2 → R1-G2 → R1-Y2`)              | Tăng thời gian `+1s` (vòng `1..99`); nhấn giữ `0.5s` đặt về `1s`, giữ tiếp tự tăng mỗi `200 ms`                   |
| **Nút 3 (D9 – `PC7`)**  | Không tác động                                                                                                  | Chuyển pha đèn trước đó theo chiều ngược (`G1-R2 → R1-Y2 → R1-G2 → Y1-R2`)          | Giảm thời gian `-1s` (vòng `99..1`); nhấn giữ `0.5s` đặt về `1s`, giữ tiếp tự giảm mỗi `200 ms`                   |
| **Nút 4 (D10 – `PB6`)** | Chuyển đổi hiển thị LCD giữa trang Đếm ngược và trang DHT20 chi tiết                                    | Đưa về pha mặc định an toàn `GREEN1_RED2` (đi qua pha đệm Vàng 2s nếu L2 đang Xanh) | Chuyển mục `RED → YELLOW → GREEN`; tại `GREEN` kiểm tra hợp lệ & lưu; tại `INVALID` khôi phục preview để chỉnh lại |
| **Nút USER (`PC13`)**    | Cấu hình sẵn ở chế độ Input (`BTN_USER`), dự phòng cho kiểm thử phần cứng (Bước 3.3) và mở rộng | Dự phòng                                                                                         | Dự phòng                                                                                                                               |

---

## 2.2 Máy trạng thái chuyển chế độ

![Hình 2.1: Máy trạng thái chuyển đổi giữa các chế độ](./figures/hinh_2_1_fsm_mode.png)

*Hình 2.1: Máy trạng thái chuyển đổi giữa các chế độ*

| Chế độ hiện tại       | Sự kiện                                                                                                 | Chế độ kế tiếp             | Hành động khi chuyển                                                                                                                                                      |
| -------------------------- | --------------------------------------------------------------------------------------------------------- | ------------------------------- | ----------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| *(Reset / Khởi động)* | `startup_complete_task` (Timeout one-shot `1.5 s`)                                                    | `AUTOMATIC` (`MODE_NORMAL`) | Bật `LED_PA5`, đăng ký 5 task FSM, vào `INIT` → `GREEN1_RED2`, nạp `timer 0 = 5000 ms`, `timer 1 = 1000 ms`.                                                 |
| `AUTOMATIC`              | Timeout `T_green` / `T_yellow` hoặc nhấn `BTN_4` (D10)                                            | `AUTOMATIC` *(tự lặp)*    | Chuyển sang pha tiếp theo trong chu kỳ 4 pha Auto; hoặc đảo trang LCD (Đếm ngược ↔ DHT20 chi tiết).                                                               |
| `AUTOMATIC`              | Nhấn `BTN_1` (D7)                                                                                      | `MANUAL` (`MODE_MANUAL`)    | Xóa `TIMER_AUTO_PHASE`, `TIMER_AUTO_1S`, xóa cờ nút, giữ nguyên `(g_color_dir1, g_color_dir2)` (kể cả pha Vàng), đặt `status = INIT`.                      |
| `MANUAL`                 | Nhấn `BTN_2` (D8), `BTN_3` (D9) hoặc `BTN_4` (D10)                                                | `MANUAL` *(tự lặp)*       | Chuyển pha đèn thuận/ngược qua pha Vàng trung gian; hoặc reset an toàn về `GREEN1_RED2` (qua pha đệm Vàng `2 s` nếu L2 đang Xanh).                         |
| `MANUAL`                 | Nhấn `BTN_1` (D7)                                                                                      | `TUNING` (`MODE_CONFIG`)    | Xóa `TIMER_MANUAL_SAFE`, xóa cờ nút, đặt `status = INIT` (sao chép `g_time_preview = g_time_cfg`, tắt 2 đèn chuẩn bị nhấp nháy `1 Hz`).                 |
| `TUNING`                 | Nhấn / nhấn giữ `BTN_2`, `BTN_3` hoặc nhấn `BTN_4` ở `RED`/`YELLOW`                       | `TUNING` *(tự lặp)*       | Tăng/giảm `g_time_preview` trong `[1..99]` s (nhấn giữ `0.5 s` về `1 s`, lặp `200 ms`); hoặc chuyển sang mục đèn kế tiếp (`RED → YELLOW → GREEN`). |
| `TUNING`                 | Nhấn `BTN_4` (D10) ở `SET_GREEN` **không hợp lệ** (`R != Y + G`, `R <= Y`, `R <= G`) | `TUNING` (`INVALID`)        | Không ghi đè `g_time_cfg`, hiển thị mã lỗi `CONFIG ERR` lên LCD, nhấp nháy Đỏ cảnh báo (nhấn `BTN_4` khôi phục preview để chỉnh lại).              |
| `TUNING`                 | Nhấn `BTN_4` (D10) ở `SET_GREEN` **hợp lệ** (`CONFIG_OK`)                                 | `AUTOMATIC` (`MODE_NORMAL`) | Lưu `g_time_cfg = g_time_preview`, xóa `g_config_error`, tắt blink, đặt `status = INIT` để chạy chu kỳ mới.                                                   |
| `TUNING`                 | Nhấn `BTN_1` (D7) *(Hủy chỉnh sửa)*                                                               | `AUTOMATIC` (`MODE_NORMAL`) | Hủy `g_time_preview` (giữ nguyên `g_time_cfg` cũ), xóa `g_config_error`, tắt blink, đặt `status = INIT`.                                                      |

---

## 2.3 Phân tích chuyển đổi giữa các chế độ lớn

Mỗi cung chuyển giữa các chế độ lớn đều được điều phối tập trung bởi `fsm_mode_run()` (hoặc `save_and_exit_to_auto()` khi lưu cấu hình hợp lệ) theo quy trình 3 bước chuẩn: **Dọn dẹp chế độ cũ → Cập nhật `g_mode` và `status` → Khởi tạo chế độ mới (`INIT`)**. Dưới đây là phân tích chi tiết theo đúng 5 tiêu chí đánh giá.

---

### 2.3.1 Từ chế độ tự động sang chế độ bằng tay (`MODE_NORMAL → MODE_MANUAL`)

- **Điều kiện kích hoạt:** Người dùng nhấn `BTN_1` (D7) khi `g_mode == MODE_NORMAL`.
- **Trạng thái đích:** `g_mode = MODE_MANUAL`, `status = INIT`.

| Tiêu chí phân tích                                        | Xử lý cụ thể trong hệ thống                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                           |
| ------------------------------------------------------------- | ----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| **1. Trạng thái đèn 2 tuyến ngay sau khi chuyển** | Hai biến `g_color_dir1`, `g_color_dir2` được **giữ nguyên**. Ở chu kỳ kế tiếp (`50 ms`), `INIT` ánh xạ trực tiếp sang đúng pha đang sáng (`GREEN1_RED2 → GREEN1_RED2`, `YELLOW1_RED2 → YELLOW1_RED2`, `RED1_GREEN2 → RED1_GREEN2`, `RED1_YELLOW2 → RED1_YELLOW2`). Nếu chuyển đúng lúc đèn **Vàng**, hệ thống vẫn giữ nguyên pha Vàng, không nhảy đột ngột sang Xanh.                                                                                                                                                                                                                  |
| **2. Software timer & Task trong scheduler**            | Gọi `clearTimer(TIMER_AUTO_PHASE)` và `clearTimer(TIMER_AUTO_1S)` để dừng chuyển pha tự động và dừng đếm ngược 1 s; gọi `button_clear_all()` tránh đọc trùng nút. Toàn bộ 6 task tuần hoàn trong scheduler (`button_reading`, `timerRun`, `dht20_read`, `fsm_run`, `lcd_update`, `fsm_tuning_blink`) vẫn duy trì (riêng one-shot `startup_complete_task` đã tự xóa sau 1.5 s khởi động); bên trong `fsm_run()`, `fsm_automatic_run()` tự bỏ qua (`g_mode != MODE_NORMAL`) và `fsm_manual_run()` bắt đầu thực thi, còn `lcd_update()` chuyển sang gọi `fsm_manual_lcd_draw()`. |
| **3. Xử lý các biến đếm thời gian**              | Bộ cấu hình `g_time_cfg` được giữ nguyên; biến đếm ngược `s_rem_phase` và `g_time_runtime1/2` ngừng cập nhật vì chế độ Bằng tay không đếm ngược theo giây.                                                                                                                                                                                                                                                                                                                                                                                                                                                                |
| **4. Thay đổi hiển thị trên LCD**                  | Chuyển từ màn hình `AUTO` (đếm ngược + DHT20) sang màn hình Bằng tay:• Dòng 0: `MODE: MANUAL    `• Dòng 1: `L1:GRN   L2:RED ` *(hiển thị đúng cặp màu hiện tại: `GRN` / `YEL` / `RED`)*.                                                                                                                                                                                                                                                                                                                                                                                                                               |
| **5. Đảm bảo an toàn (không 2 tuyến cùng Xanh)** | Kế thừa trực tiếp một trạng thái kết hợp hợp lệ từ Tự động; toàn bộ các trạng thái trong `fsm_manual` chỉ chứa 4 cặp đối nghịch `(G,R)`, `(Y,R)`, `(R,G)`, `(R,Y)`. Ngoài ra, khi người dùng nhấn `BTN_4` để reset từ `RED1_GREEN2` về mặc định, hệ thống bắt buộc đi qua pha đệm `SAFE_TRANSITION` (Vàng tuyến 2 trong `2 s`) trước khi bật Xanh tuyến 1.                                                                                                                                                                                                                             |

---

### 2.3.2 Từ chế độ bằng tay sang chế độ chỉnh thời gian (`MODE_MANUAL → MODE_CONFIG`)

- **Điều kiện kích hoạt:** Người dùng nhấn `BTN_1` (D7) khi `g_mode == MODE_MANUAL`.
- **Trạng thái đích:** `g_mode = MODE_CONFIG`, `status = INIT` → `SET_RED`.

| Tiêu chí phân tích                                        | Xử lý cụ thể trong hệ thống                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                          |
| ------------------------------------------------------------- | -------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| **1. Trạng thái đèn 2 tuyến ngay sau khi chuyển** | `INIT` lập tức gọi `traffic_set(1, OFF)` và `traffic_set(2, OFF)` để tắt sạch trạng thái cũ, sau đó chuyển sang `SET_RED`. Task `fsm_tuning_blink()` bắt đầu nhấp nháy đèn **Đỏ** trên cả 2 tuyến ở tần số `1 Hz` (`500 ms` sáng / `500 ms` tắt) báo hiệu đang cấu hình.                                                                                                                                                                                                                                         |
| **2. Software timer & Task trong scheduler**            | Gọi `clearTimer(TIMER_MANUAL_SAFE)` (đề phòng chuyển chế độ ngay giữa pha đệm 2 s) và `button_clear_all()`. Trong 6 task tuần hoàn (`button_reading`, `timerRun`, `dht20_read`, `fsm_run`, `lcd_update`, `fsm_tuning_blink`): `button_reading`, `timerRun`, `dht20_read` tiếp tục chạy nền; bên trong `fsm_run()`, `fsm_manual_run()` ngừng xử lý còn `fsm_tuning_run()` kích hoạt; `fsm_tuning_blink()` (`500 ms`) bắt đầu đảo đèn 1 Hz và `lcd_update()` chuyển sang gọi `fsm_tuning_lcd_draw()`. |
| **3. Xử lý các biến đếm thời gian**              | Sao chép bản nháp `g_time_preview = g_time_cfg`, đặt `g_config_item = CONFIG_ITEM_RED`, `g_config_error = CONFIG_OK`. Mọi thao tác tăng/giảm (`BTN_2`/`BTN_3`) chỉ thay đổi trên `g_time_preview`, đảm bảo `g_time_cfg` gốc không bị hỏng nếu người dùng hủy giữa chừng.                                                                                                                                                                                                                                                          |
| **4. Thay đổi hiển thị trên LCD**                  | Chuyển từ màn hình `MODE: MANUAL` sang màn hình cấu hình mục đầu tiên:• Dòng 0: `CONFIG RED      `• Dòng 1: `TIME = 08s      ` *(hiển thị giá trị `g_time_preview.red`)*.                                                                                                                                                                                                                                                                                                                                                                    |
| **5. Đảm bảo an toàn (không 2 tuyến cùng Xanh)** | Không bật đèn Xanh liên tục cho phương tiện lưu thông; cả 2 tuyến chỉ nhấp nháy đồng bộ `1 Hz` theo màu mục đang chỉnh để báo hiệu trạng thái cài đặt/bảo trì.                                                                                                                                                                                                                                                                                                                                                                         |

---

### 2.3.3 Từ chế độ chỉnh thời gian về chế độ tự động (`MODE_CONFIG → MODE_NORMAL`)

Việc quay về `MODE_NORMAL` xảy ra theo **2 kịch bản** khác nhau:

#### a) Kiểm tra tính hợp lệ của thời gian mới (khi nhấn `BTN_4` tại `SET_GREEN`)

Trước đó, khi chỉnh bằng `BTN_2`/`BTN_3`, mọi giá trị đã được ràng buộc vòng trong đoạn $[1, 99]$ giây (không bao giờ bằng `0`). Tại bước xác nhận, hàm `validate_config_values()` kiểm tra tuần tự 3 điều kiện:

| Thứ tự | Điều kiện vi phạm     | Mã lỗi (`g_config_error`)  | Hiển thị LCD                     | Cách xử lý                                               |
| -------- | ------------------------- | ------------------------------ | ---------------------------------- | ----------------------------------------------------------- |
| 1        | `red <= yellow`         | `CONFIG_ERR_RED_LE_YELLOW`   | `CONFIG ERR` / `RED <= YELLOW` | Vào `INVALID`, không lưu `g_time_cfg`                |
| 2        | `red <= green`          | `CONFIG_ERR_RED_LE_GREEN`    | `CONFIG ERR` / `RED <= GREEN`  | Vào `INVALID`, không lưu `g_time_cfg`                |
| 3        | `red != yellow + green` | `CONFIG_ERR_RED_NE_Y_PLUS_G` | `CONFIG ERR` / `R != Y + G`    | Vào `INVALID`, không lưu `g_time_cfg`                |
| 4        | Thỏa mãn tất cả       | `CONFIG_OK`                  | Chuyển về màn hình `AUTO`    | Lưu `g_time_cfg = g_time_preview` → về `MODE_NORMAL` |

- Khi ở `INVALID`, cả 2 tuyến nhấp nháy **Đỏ** cảnh báo: nhấn `BTN_4` để khôi phục `g_time_preview = g_time_cfg` và quay lại `SET_RED` chỉnh lại; hoặc nhấn `BTN_1` để hủy.
- **Kịch bản Hủy (nhấn `BTN_1` ở bất kỳ trạng thái nào trong `MODE_CONFIG`):** Bỏ qua `g_time_preview`, giữ nguyên `g_time_cfg` cũ, xóa `g_config_error` và chuyển về `MODE_NORMAL` (`INIT`).

#### b) Phân tích 5 tiêu chí khi áp dụng trở lại `MODE_NORMAL` (chung cho cả Lưu và Hủy)

| Tiêu chí phân tích                                        | Xử lý cụ thể trong hệ thống                                                                                                                                                                                                                                                                                                                                                                                                                                                                                             |
| ------------------------------------------------------------- | ----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| **1. Trạng thái đèn 2 tuyến ngay sau khi chuyển** | `INIT` luôn khởi động lại từ pha chuẩn duy nhất `GREEN1_RED2`: Tuyến 1 bật **Xanh**, Tuyến 2 bật **Đỏ**.                                                                                                                                                                                                                                                                                                                                                                                        |
| **2. Software timer & Task trong scheduler**            | Đặt `s_blink_on = 0` và `g_mode = MODE_NORMAL` nên `fsm_tuning_blink()` tự động dừng. Trong 6 task tuần hoàn (`button_reading`, `timerRun`, `dht20_read`, `fsm_run`, `lcd_update`, `fsm_tuning_blink`), `fsm_run()` chuyển quyền điều khiển sang `fsm_automatic_run()` (`INIT`) gọi `button_clear_all()` và nạp lại `setTimer(TIMER_AUTO_PHASE, g_time_cfg.green * 1000)`, `setTimer(TIMER_AUTO_1S, 1000)`; `lcd_update()` chuyển sang gọi `fsm_automatic_lcd_draw()`. |
| **3. Xử lý các biến đếm thời gian**              | Nạp `s_rem_phase = g_time_cfg.green`; cập nhật lại bộ đếm hiển thị theo `g_time_cfg` (mới nếu Lưu, cũ nếu Hủy): `g_time_runtime1.green = g_time_cfg.green` và `g_time_runtime2.red = g_time_cfg.green + g_time_cfg.yellow = g_time_cfg.red`.                                                                                                                                                                                                                                                          |
| **4. Thay đổi hiển thị trên LCD**                  | Đặt lại `s_lcd_view = LCD_VIEW_TRAFFIC` và vẽ lại màn hình Tự động:• Dòng 0: `AUTO 25.3C 60%  `• Dòng 1: `L1:G04   L2:R06 ` *(ví dụ khi lưu cấu hình mới `R=6, Y=2, G=4`)*.                                                                                                                                                                                                                                                                                                                    |
| **5. Đảm bảo an toàn (không 2 tuyến cùng Xanh)** | Nhờ kiểm tra bắt buộc $T_{\text{RED}} = T_{\text{GREEN}} + T_{\text{YELLOW}}$ trước khi lưu và luôn reset sạch về pha gốc `GREEN1_RED2`, hai tuyến luôn lệch pha chính xác tuyệt đối và không bao giờ cùng bật đèn Xanh.                                                                                                                                                                                                                                                                       |

---

# 3. Hiện thực dự án

## 3.1 Kết nối phần cứng

Tra cứu từ schematic hàng chân Arduino Uno R3 (`CON2`) trên mạch **XNUCLEO-F103RB**:

| Thiết bị          | Chân Arduino  | Chân STM32                  | Chế độ GPIO      | Tên (User Label)              |
| ------------------- | -------------- | ---------------------------- | ------------------- | ------------------------------ |
| Đèn giao thông 1 | D3             | `PB3`                      | Output Push-Pull    | `TL1_A`                      |
| Đèn giao thông 1 | D4             | `PB5`                      | Output Push-Pull    | `TL1_B`                      |
| Đèn giao thông 2 | D5             | `PB4`                      | Output Push-Pull    | `TL2_A`                      |
| Đèn giao thông 2 | D6             | `PB10`                     | Output Push-Pull    | `TL2_B`                      |
| Nút nhấn 1, 2     | D7, D8         | `PA8`, `PA9`             | Input, No Pull      | `BTN_1`, `BTN_2`           |
| Nút nhấn 3, 4     | D9, D10        | `PC7`, `PB6`             | Input, No Pull      | `BTN_3`, `BTN_4`           |
| LED trên mạch     | –             | `PA5`, `PC9`             | Output Push-Pull    | `LED_PA5`, `LED_PC9`       |
| Nút USER           | –             | `PC13`                     | Input, No Pull      | `BTN_USER`                   |
| DHT20, LCD (I2C)    | Khe I2C (đỏ) | `PB8` (SCL), `PB9` (SDA) | `I2C1`            | DHT20: `0x38`, LCD: `0x27` |
| Debug (bắt buộc)  | ST-LINK        | `PA13`, `PA14`           | `SYS_Serial_Wire` | `SWDIO`, `SWCLK`           |

### Bảng tổ hợp 2 tín hiệu điều khiển module đèn giao thông

| Tín hiệu A (`TLx_A`) | Tín hiệu B (`TLx_B`) | Trạng thái đèn |
| ------------------------ | ------------------------ | ------------------ |
| `0`                    | `0`                    | Tắt (`OFF`)     |
| `0`                    | `1`                    | Xanh (`GREEN`)   |
| `1`                    | `0`                    | Vàng (`YELLOW`) |
| `1`                    | `1`                    | Đỏ (`RED`)     |

*(Lưu ý: Xác nhận lại tổ hợp `01` và `10` trên module thực tế ở Bước 3.2; nếu đảo Xanh/Vàng thì đổi 2 nhánh `GREEN`/`YELLOW` trong `traffic_light.c`.)*

### Trích đoạn cấu hình GPIO (`main.c` – `MX_GPIO_Init`)

```c
static void MX_GPIO_Init(void) {
  GPIO_InitTypeDef GPIO_InitStruct = {0};

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOC_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(LED_PA5_GPIO_Port, LED_PA5_Pin, GPIO_PIN_RESET);
  HAL_GPIO_WritePin(GPIOB, TL2_B_Pin | TL1_A_Pin | TL2_A_Pin | TL1_B_Pin, GPIO_PIN_RESET);
  HAL_GPIO_WritePin(LED_PC9_GPIO_Port, LED_PC9_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pins : BTN_USER_Pin BTN_3_Pin */
  GPIO_InitStruct.Pin = BTN_USER_Pin | BTN_3_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

  /*Configure GPIO pin : LED_PA5_Pin */
  GPIO_InitStruct.Pin = LED_PA5_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(LED_PA5_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pins : TL2_B_Pin TL1_A_Pin TL2_A_Pin TL1_B_Pin */
  GPIO_InitStruct.Pin = TL2_B_Pin | TL1_A_Pin | TL2_A_Pin | TL1_B_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

  /*Configure GPIO pin : LED_PC9_Pin */
  GPIO_InitStruct.Pin = LED_PC9_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(LED_PC9_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pins : BTN_1_Pin BTN_2_Pin */
  GPIO_InitStruct.Pin = BTN_1_Pin | BTN_2_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /*Configure GPIO pin : BTN_4_Pin */
  GPIO_InitStruct.Pin = BTN_4_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(BTN_4_GPIO_Port, &GPIO_InitStruct);
}
```

---

## 3.2 Hiện thực Scheduler

### 3.2.1 Lựa chọn cấu trúc dữ liệu

Nhóm lựa chọn cài đặt danh sách task bằng **Mảng tĩnh sắp xếp theo Delay tương đối (Sorted Relative-Delay Array / Delta Queue)** với kích thước tối đa `SCH_MAX_TASKS = 40`:

| Tiêu chí                                 | Mảng tĩnh (Array – **Lựa chọn của nhóm**)                         | Danh sách liên kết (Linked List)                    |
| ------------------------------------------ | ------------------------------------------------------------------------------ | ------------------------------------------------------ |
| **Cấp phát bộ nhớ**              | Tĩnh hoàn toàn, không dùng `malloc`/`free`, không phân mảnh RAM    | Cần cấp phát động hoặc memory pool tự quản lý |
| **Tính tất định (Real-time)**    | Cao, bộ nhớ cố định biết trước khi biên dịch                         | Nguy cơ rò rỉ/hết heap nếu xóa không cẩn thận |
| **Độ phức tạp `SCH_Update`**   | **$O(1)$** (chỉ thao tác `SCH_tasks_G[0]`)                         | $O(1)$ (chỉ thao tác `head`)                     |
| **Độ phức tạp `SCH_Add_Task`** | $O(n)$ (dịch phần tử, nhưng với $n \le 40$ rất nhỏ trên Cortex-M3) | $O(n)$ tìm vị trí, $O(1)$ chèn con trỏ        |

**Ý tưởng tổ chức Delta Queue:** Danh sách `SCH_tasks_G[0 .. SCH_count-1]` luôn được giữ sắp xếp theo thời điểm chạy. Phần tử `SCH_tasks_G[i].Delay` lưu **số tick chênh lệch so với task đứng ngay trước nó**. Nhờ vậy, mỗi khi ngắt timer `10 ms` xảy ra, `SCH_Update()` chỉ cần giảm `SCH_tasks_G[0].Delay` — đạt **$O(1)$ tuyệt đối** và giữ thời gian nằm trong ISR cực ngắn. Ngoài ra, mọi thao tác sửa mảng đều được bảo vệ vùng găng bằng thanh ghi `PRIMASK` (`__disable_irq()` / `__set_PRIMASK()`).

```c
#define SCH_MAX_TASKS   40
#define NO_TASK_ID      0U

typedef struct {
    void (*pTask)(void);   /* Con trỏ tới hàm task */
    uint32_t Delay;        /* Số tick còn lại tương đối so với task trước */
    uint32_t Period;       /* Chu kỳ lặp (tick); 0 = one-shot task */
    uint8_t RunMe;         /* Cờ báo task sẵn sàng thực thi */
    uint32_t TaskID;       /* Mã định danh duy nhất khác 0 */
} sTask;

sTask SCH_tasks_G[SCH_MAX_TASKS];
static volatile uint8_t SCH_count = 0;
static uint32_t next_task_id = 1;
```

### 3.2.2 Hiện thực các hàm

| Hàm                   | Độ phức tạp                                                         | Giải thích                                                                                                                                                                                                                                                                                                                                                                                                                                             |
| ---------------------- | ----------------------------------------------------------------------- | -------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| `SCH_Init`           | $O(N)$                                                                | Đặt `SCH_count = 0`, `next_task_id = 1` và xóa sạch toàn bộ `SCH_MAX_TASKS` phần tử trong mảng.                                                                                                                                                                                                                                                                                                                                          |
| `SCH_Add_Task`       | $O(n)$                                                                | Duyệt tìm vị trí `i` thỏa `time_to_run < SCH_tasks_G[i].Delay` (vừa duyệt vừa trừ `time_to_run -= SCH_tasks_G[i].Delay`), dịch phải các phần tử từ `i` trở đi, chèn task mới, và trừ `SCH_tasks_G[i+1].Delay -= time_to_run` để bảo toàn thời điểm chạy của các task phía sau. Cấp phát `TaskID` duy nhất tăng dần.                                                                                     |
| `SCH_Delete_Task`    | $O(n)$                                                                | Tìm task có `TaskID` trùng khớp tại vị trí `index`, cộng bù `SCH_tasks_G[index+1].Delay += SCH_tasks_G[index].Delay` để không làm lệch thời gian task phía sau, sau đó dịch trái mảng và giảm `SCH_count`.                                                                                                                                                                                                                |
| `SCH_Update`         | **$O(1)$**                                                      | Gọi trong ngắt `TIM2` mỗi `10 ms`. Nếu `SCH_count > 0`, giảm `SCH_tasks_G[0].Delay` (nếu `> 0`), và dựng `SCH_tasks_G[0].RunMe = 1` khi `Delay == 0`.                                                                                                                                                                                                                                                                              |
| `SCH_Dispatch_Tasks` | $O(1)$ mỗi lần kiểm tra / $O(n)$ khi chèn lại task tuần hoàn | Gọi trong `while (1)`. Lặp lấy task đầu đang sẵn sàng (`Delay == 0` hoặc `RunMe > 0`), xóa khỏi đầu mảng **trước khi chạy** (tránh lỗi nếu chính task đó thêm/xóa task khác). Nếu `Period > 0` (task tuần hoàn), chèn lại với `Delay = Period` và giữ nguyên `TaskID`; nếu `Period == 0` (**one-shot task**), không chèn lại → task tự xóa. Cuối cùng gọi `(*current.pTask)()`. |

```c
/* Called in TIM2 ISR: O(1) */
void SCH_Update(void) {
    if (SCH_count == 0) {
        return;
    }

    if (SCH_tasks_G[0].Delay > 0) {
        SCH_tasks_G[0].Delay--;
    }

    if (SCH_tasks_G[0].Delay == 0) {
        SCH_tasks_G[0].RunMe = 1;
    }
}
```

### 3.2.3 Danh sách task trong hệ thống & Tính toán chu kỳ ngắt Timer

- **Cấu hình TIM2:** Xung nhịp `APB1 Timer Clock` ($f_{\text{TIM}}$) sử dụng HSI = `8 MHz`, `Prescaler (PSC) = 7999`, `Counter Period (ARR) = 9`, bật ngắt `TIM2 global interrupt` trong NVIC.
- **Công thức chu kỳ ngắt (tick):**
  $$
  T = \frac{(\text{PSC} + 1) \times (\text{ARR} + 1)}{f_{\text{TIM}}} = \frac{(7999 + 1) \times (9 + 1)}{8\,000\,000} = 0.01\text{ s} = 10\text{ ms}
  $$

| Task                      | Delay (ms)               | Period (ms)                | Mô tả                                                                                                                                        |
| ------------------------- | ------------------------ | -------------------------- | ---------------------------------------------------------------------------------------------------------------------------------------------- |
| `button_reading`        | `0`                    | `10` (`1` tick)        | Đọc trạng thái 4 nút nhấn `BTN_1..BTN_4`, chống dội 30 ms và phát hiện nhấn giữ                                                 |
| `timerRun`              | `0`                    | `10` (`1` tick)        | Cập nhật 4 kênh software timer và dựng cờ `timer_flag[]`                                                                               |
| `fsm_run`               | `0` *(sau startup)*  | `50` (`5` tick)        | Điều phối chuyển chế độ và chạy 3 máy trạng thái (`fsm_mode_run`, `fsm_automatic_run`, `fsm_manual_run`, `fsm_tuning_run`) |
| `dht20_read`            | `100`                  | `1000` (`100` tick)    | Đọc cảm biến DHT20 kiểu 2 bước non-blocking (1 s kích đo, 1 s đọc & kiểm tra CRC-8)                                                |
| `lcd_update`            | `20` *(sau startup)* | `100` (`10` tick)      | Cập nhật màn hình LCD theo chế độ hiện tại khi có cờ `g_lcd_dirty`                                                                |
| `fsm_tuning_blink`      | `40` *(sau startup)* | `500` (`50` tick)      | Nhấp nháy đèn 2 tuyến tần số `1 Hz` (đảo trạng thái mỗi `500 ms`) trong `MODE_CONFIG`                                        |
| `startup_complete_task` | `1500`                 | **`0` (One-shot)** | Chạy đúng 1 lần sau 1.5 s màn hình chào: bật `LED_PA5`, đăng ký `fsm_run`, `lcd_update`, `fsm_tuning_blink` rồi tự xóa   |

---

## 3.3 Hiện thực các module phụ trợ

### 3.3.1 Software Timer (`software_timer.h/.c`)

Cung cấp 4 kênh bộ đếm phần mềm (`TIMER_AUTO_PHASE = 0`, `TIMER_AUTO_1S = 1`, `TIMER_MANUAL_SAFE = 2`, `TIMER_GENERAL = 3`) với độ phân giải `10 ms`. Khi gọi `setTimer(idx, duration_ms)`, bộ đếm nạp `ticks = duration_ms / 10` và xóa `timer_flag[idx] = 0`. Task `timerRun()` giảm các bộ đếm mỗi `10 ms` và dựng `timer_flag[idx] = 1` khi về 0.

### 3.3.2 Button (`button.h/.c`)

Mỗi nút trong 4 nút (`BTN_1..BTN_4`) chạy một máy trạng thái con 4 trạng thái (`BTN_RELEASED → BTN_DEBOUNCE → BTN_PRESSED → BTN_HOLD`) mỗi `10 ms`:

- **Chống dội (Debounce):** yêu cầu đọc mức nhấn (`GPIO_PIN_RESET`) ổn định 3 mẫu liên tiếp (`30 ms`) mới xác nhận nhấn và dựng `s_pressed_flag`.
- **Nhấn giữ (Long press & Auto-repeat):** giữ liên tục `500 ms` dựng `s_long_pressed_flag` (dùng đặt nhanh về `1s` trong chế độ chỉnh thời gian); tiếp tục giữ sẽ tự dựng `s_hold_flag` lặp lại mỗi `200 ms`.
- Các hàm `isButtonPressed()`, `isButtonLongPressed()`, `isButtonHold()` tự động xóa cờ ngay sau khi đọc để tránh nhận lặp nhiều lần.

### 3.3.3 Module điều khiển đèn giao thông (`traffic_light.h/.c`)

Cung cấp duy nhất hàm `traffic_set(uint8_t road, Color_t color)` đóng gói hoàn toàn `HAL_GPIO_WritePin` lên 2 cặp chân `TL1_A/TL1_B` (Tuyến 1) và `TL2_A/TL2_B` (Tuyến 2) theo bảng tổ hợp 4 trạng thái ở Mục 3.1.

### 3.3.4 DHT20 và LCD (`dht20.h/.c`, `lcd.h/.c`)

- **DHT20 (địa chỉ I2C 7-bit: `0x38`, dịch trái 1 bit thành `0x70`):**
  - `dht20_init()` kiểm tra thanh ghi trạng thái (`0x71`), nếu chưa hiệu chuẩn `(status & 0x18) != 0x18` sẽ reset các thanh ghi `0x1B, 0x1C, 0x1E` theo datasheet.
  - `dht20_read()` chạy non-blocking 2 bước: bước 1 gửi lệnh kích đo `{0xAC, 0x33, 0x00}`; bước 2 (1 giây sau, đảm bảo $\ge 80\text{ ms}$) đọc 7 byte, kiểm tra bit bận `buf[0] & 0x80` và kiểm tra **CRC-8** (đa thức `0x31`).
  - **Công thức chuyển đổi** sang số nguyên fixed-point ×10 (tránh dùng `float` tốn bộ nhớ):
    $$
    \text{RH}_{\times 10} = \left\lfloor \frac{\text{raw\_humi} \times 1000}{2^{20}} \right\rfloor, \qquad T_{\times 10} = \left\lfloor \frac{\text{raw\_temp} \times 2000}{2^{20}} \right\rfloor - 500
    $$
- **LCD 16×2 I2C (địa chỉ 7-bit: `0x27`, dịch trái 1 bit thành `0x4E`):**
  - Giao tiếp chế độ 4-bit qua IC mở rộng PCF8574 (`EN`, `RS`, đèn nền `BL = 1`), timeout I2C giới hạn `15 ms` để không làm nghẽn scheduler nếu lỏng dây. Header `lcd.h` hoàn toàn không include HAL.

### Bảng tổng hợp API các module phụ trợ

| Module         | File                      | Các hàm chính (API)                                                                                                                  |
| -------------- | ------------------------- | --------------------------------------------------------------------------------------------------------------------------------------- |
| Software Timer | `software_timer.h / .c` | `setTimer(idx, ms)`, `clearTimer(idx)`, `timerRun()`                                                                              |
| Button         | `button.h / .c`         | `button_reading()`, `isButtonPressed(i)`, `isButtonLongPressed(i)`, `isButtonHold(i)`, `button_clear_all()`                   |
| Traffic light  | `traffic_light.h / .c`  | `traffic_set(road, color)`                                                                                                            |
| DHT20          | `dht20.h / .c`          | `dht20_init()`, `dht20_read()`                                                                                                      |
| LCD            | `lcd.h / .c`            | `lcd_init()`, `lcd_clear_display()`, `lcd_goto_XY(r, c)`, `lcd_send_string(s)`, `lcd_send_data(c)`, `lcd_send_number_2d(n)` |

---

## 3.4 Thiết kế máy trạng thái

### 3.4.1 Máy trạng thái chế độ tự động (`fsm_automatic`)

![Hình 3.1: Máy trạng thái chế độ tự động](./figures/hinh_3_1_fsm_automatic.png)

*Hình 3.1: Máy trạng thái chế độ tự động*

| Trạng thái     | Tuyến 1           | Tuyến 2           | Sự kiện                                               | Trạng thái kế |
| ---------------- | ------------------ | ------------------ | ------------------------------------------------------- | ---------------- |
| `INIT`         | Tắt → khởi tạo | Tắt → khởi tạo | Tự động (nạp `timer0 = T_green`, `timer1 = 1s`) | `GREEN1_RED2`  |
| `GREEN1_RED2`  | Xanh               | Đỏ               | `timer_flag[0] == 1` (hết `T_green`)               | `YELLOW1_RED2` |
| `YELLOW1_RED2` | Vàng              | Đỏ               | `timer_flag[0] == 1` (hết `T_yellow`)              | `RED1_GREEN2`  |
| `RED1_GREEN2`  | Đỏ               | Xanh               | `timer_flag[0] == 1` (hết `T_green`)               | `RED1_YELLOW2` |
| `RED1_YELLOW2` | Đỏ               | Vàng              | `timer_flag[0] == 1` (hết `T_yellow`)              | `GREEN1_RED2`  |

### 3.4.2 Máy trạng thái chế độ bằng tay (`fsm_manual`)

![Hình 3.2: Máy trạng thái chế độ bằng tay](./figures/hinh_3_2_fsm_manual.png)

*Hình 3.2: Máy trạng thái chế độ bằng tay*

| Trạng thái        | Tuyến 1           | Tuyến 2           | Sự kiện                                      | Trạng thái kế                                          |
| ------------------- | ------------------ | ------------------ | ---------------------------------------------- | --------------------------------------------------------- |
| `INIT`            | Kế thừa từ Auto | Kế thừa từ Auto | Ánh xạ theo `(g_color_dir1, g_color_dir2)` | Pha `MAN_*` tương ứng                                |
| `GREEN1_RED2`     | Xanh               | Đỏ               | `BTN_2` / `BTN_3`                          | `YELLOW1_RED2` / `RED1_YELLOW2`                       |
| `YELLOW1_RED2`    | Vàng              | Đỏ               | `BTN_2` / `BTN_3` hoặc `BTN_4`          | `RED1_GREEN2` / `GREEN1_RED2`                         |
| `RED1_GREEN2`     | Đỏ               | Xanh               | `BTN_2` / `BTN_3` / `BTN_4`              | `RED1_YELLOW2` / `YELLOW1_RED2` / `SAFE_TRANSITION` |
| `RED1_YELLOW2`    | Đỏ               | Vàng              | `BTN_2` hoặc `BTN_4` / `BTN_3`          | `GREEN1_RED2` / `RED1_GREEN2`                         |
| `SAFE_TRANSITION` | Đỏ               | Vàng (2s)         | `timer_flag[2] == 1`                         | `GREEN1_RED2`                                           |

### 3.4.3 Máy trạng thái chế độ chỉnh thời gian (`fsm_tuning`)

![Hình 3.3: Máy trạng thái chế độ chỉnh thời gian](./figures/hinh_3_3_fsm_tuning.png)

*Hình 3.3: Máy trạng thái chế độ chỉnh thời gian*

| Trạng thái   | Đèn 2 tuyến        | Sự kiện                                   | Trạng thái kế               |
| -------------- | --------------------- | ------------------------------------------- | ------------------------------ |
| `INIT`       | Tắt                  | `preview = cfg`, `err = OK`             | `SET_RED`                    |
| `SET_RED`    | Blink Đỏ 2 Hz       | `BTN_2`/`BTN_3` (`+/-1s`) ; `BTN_4` | `SET_RED` ; `SET_YELLOW`   |
| `SET_YELLOW` | Blink Vàng 2 Hz      | `BTN_2`/`BTN_3` (`+/-1s`) ; `BTN_4` | `SET_YELLOW` ; `SET_GREEN` |
| `SET_GREEN`  | Blink Xanh 2 Hz       | `BTN_4` hợp lệ / không hợp lệ        | `INIT` (Lưu) / `INVALID`  |
| `INVALID`    | Blink Đỏ cảnh báo | `BTN_4` (chỉnh lại) / `BTN_1` (hủy)  | `SET_RED` / `INIT`         |

---

## 3.5 Hiện thực máy trạng thái

Toàn bộ 3 file `fsm_automatic.c`, `fsm_manual.c`, `fsm_tuning.c` **không chứa bất kỳ lệnh `HAL_*` nào** và không `#include "main.h"` hay `"stm32f1xx_hal.h"`. Mọi tương tác phần cứng đều gọi thông qua API của các module ở Mục 3.3 (`traffic_set`, `isButtonPressed`, `setTimer`, `lcd_send_string`).

**Quy ước đặt tên của nhóm:**

- Tên file chữ thường nối bằng gạch dưới: `fsm_automatic.c`, `software_timer.c`, `traffic_light.c`.
- Tên hàm theo dạng `<module>_<hành_động>`: `fsm_automatic_run()`, `fsm_mode_run()`, `traffic_set()`, `button_read_task()`.
- Biến toàn cục dùng chung mang tiền tố `g_` (`g_mode`, `g_time_cfg`, `g_color_dir1`); biến nội bộ trong file `static` mang tiền tố `s_` (`s_rem_phase`, `s_blink_on`).

```c
/* Trích đoạn fsm_automatic.c (hoàn toàn không chứa lệnh HAL_*) */
void fsm_automatic_run(void) {
    if (g_mode != MODE_NORMAL) {
        return;
    }

    switch (status) {
    case INIT:
        g_config_error = CONFIG_OK;
        s_lcd_view     = LCD_VIEW_TRAFFIC;
        button_clear_all();
        enter_auto_phase(GREEN1_RED2, GREEN, RED, g_time_cfg.green);
        break;

    case GREEN1_RED2:
        if (timer_flag[TIMER_AUTO_PHASE]) {
            enter_auto_phase(YELLOW1_RED2, YELLOW, RED, g_time_cfg.yellow);
            break;
        }
        handle_auto_common_events();
        break;

    case YELLOW1_RED2:
        if (timer_flag[TIMER_AUTO_PHASE]) {
            enter_auto_phase(RED1_GREEN2, RED, GREEN, g_time_cfg.green);
            break;
        }
        handle_auto_common_events();
        break;

    case RED1_GREEN2:
        if (timer_flag[TIMER_AUTO_PHASE]) {
            enter_auto_phase(RED1_YELLOW2, RED, YELLOW, g_time_cfg.yellow);
            break;
        }
        handle_auto_common_events();
        break;

    case RED1_YELLOW2:
        if (timer_flag[TIMER_AUTO_PHASE]) {
            enter_auto_phase(GREEN1_RED2, GREEN, RED, g_time_cfg.green);
            break;
        }
        handle_auto_common_events();
        break;

    default:
        break;
    }
}
```

---

# 4. Tổng kết

## 4.1 Kết quả đạt được

| STT | Yêu cầu                                                 | Mức độ              | Ghi chú                                                                            |
| --- | --------------------------------------------------------- | ---------------------- | ----------------------------------------------------------------------------------- |
| 1   | Scheduler $O(1)$, đầy đủ Add/Delete/Update/Dispatch | **Hoàn thành** | Dùng Delta Queue mảng tĩnh + bảo vệ `PRIMASK`; `SCH_Update` đạt $O(1)$ |
| 2   | Hỗ trợ one-shot task                                    | **Hoàn thành** | Ứng dụng thực tế qua `startup_complete_task` (`Period = 0`, 1.5s)           |
| 3   | Chế độ tự động                                      | **Hoàn thành** | 4 pha luân phiên, đếm ngược 1s, đổi trang LCD                               |
| 4   | Chế độ bằng tay                                       | **Hoàn thành** | Kế thừa pha (kể cả Vàng), chuyển thuận/ngược, có pha đệm an toàn 2s    |
| 5   | Chế độ chỉnh thời gian Đỏ – Xanh – Vàng         | **Hoàn thành** | Chỉnh `1..99s`, nhấn giữ, blink 2 Hz, kiểm tra 3 điều kiện lỗi            |
| 6   | Hiển thị nhiệt độ, độ ẩm trên LCD                | **Hoàn thành** | DHT20 non-blocking 2 bước + CRC-8, hiển thị tóm tắt & chi tiết               |
| 7   | Máy trạng thái độc lập với phần cứng             | **Hoàn thành** | Kiểm tra tự động: 0 lệnh `HAL_*` trong toàn bộ `fsm_*.c/.h`              |

## 4.2 Hạn chế và hướng phát triển

- **Hạn chế:** Thời gian cài đặt `g_time_cfg` hiện lưu trên RAM nên sẽ trở về mặc định `8/3/5s` khi mất nguồn; chưa có giao tiếp UART để giám sát từ xa.
- **Hướng phát triển:** Lưu `g_time_cfg` vào Flash nội STM32F103RB để giữ cấu hình sau khi mất điện; bổ sung chế độ nhấp nháy Vàng ban đêm theo khung giờ và giao tiếp UART/Bluetooth để điều khiển từ ứng dụng di động.

## 4.3 Phân công và đóng góp

- **Hoàng Anh Duy (2310458):** Thiết kế kiến trúc, cấu hình `.ioc`, hiện thực Scheduler $O(1)$, thiết kế & hiện thực 3 máy trạng thái FSM, vẽ sơ đồ báo cáo và tích hợp hệ thống.
- **Cao Quang Đôn:** Hiện thực các module phụ trợ (`traffic_light`, `lcd`, `dht20`, `button`, `software_timer`), kiểm thử phần cứng và hoàn thiện báo cáo.
  *(Cập nhật % đóng góp chính xác khớp với trang bìa và lịch sử commit GitHub trước khi nộp.)*

---

# 5. Hướng dẫn sử dụng mã nguồn

## 5.1 Cấu trúc thư mục

```text
BTL_VXL_VDK_261/
├── document/
│   ├── BaoCao.md
│   ├── FSM.md, FSM.drawio
│   ├── HARDWARE_DEMO_GUIDE.md, hardware_pinout.md
│   └── figures/   hinh_1_2_system_architecture.png, hinh_2_1_fsm_mode.png,
│                  hinh_3_1_fsm_automatic.png, hinh_3_2_fsm_manual.png, hinh_3_3_fsm_tuning.png
├── traffic_light_asgmt/
│   ├── Core/
│   │   ├── Inc/   global.h, scheduler.h, software_timer.h, button.h,
│   │   │          traffic_light.h, dht20.h, lcd.h,
│   │   │          fsm_automatic.h, fsm_manual.h, fsm_tuning.h, main.h
│   │   └── Src/   global.c, scheduler.c, software_timer.c, button.c,
│   │              traffic_light.c, dht20.c, lcd.c,
│   │              fsm_automatic.c, fsm_manual.c, fsm_tuning.c, main.c
│   └── traffic_light.ioc
├── .gitignore
└── README.md
```

## 5.2 Build và nạp chương trình

1. Clone mã nguồn: `git clone https://github.com/anhduyhoangHCMUT/BTL_VXL_VDK_261.git`
2. Mở **STM32CubeIDE** → `File → Open Projects from File System` → chọn thư mục `traffic_light_asgmt`.
3. Kiểm tra cấu hình trong `traffic_light.ioc`: MCU `STM32F103RBTx` (`NUCLEO-F103RB`), `SYS → Debug: Serial Wire`.
4. Build (`Ctrl + B`) và nạp chương trình xuống mạch (`Run`).

## 5.3 Hướng dẫn vận hành

- Sau khi cấp nguồn/Reset, LCD hiện màn hình chào `TRAFFIC LIGHT / CO3009 - READY` trong `1.5 s`, sau đó `LED_PA5` bật sáng và hệ thống tự động chạy `MODE_NORMAL` (`L1: Xanh 5s / L2: Đỏ 8s`).
- Nhấn `BTN_4` (D10) để xem chi tiết nhiệt độ/độ ẩm DHT20.
- Nhấn `BTN_1` (D7) để chuyển vòng giữa `AUTO → MANUAL → CONFIG → AUTO`.
- Chi tiết cắm dây và kịch bản demo đầy đủ xem tại `document/HARDWARE_DEMO_GUIDE.md`.
- **Link video demo (nếu có):** `[Điền link video demo]`

---

# Tài liệu tham khảo

1. STMicroelectronics, *RM0008 – Reference Manual: STM32F101xx, STM32F102xx, STM32F103xx, STM32F105xx and STM32F107xx advanced ARM-based 32-bit MCUs*.
2. STMicroelectronics, *UM1724 – STM32 Nucleo-64 boards (MB1136) User Manual*.
3. ASAIR, *DHT20 Digital Temperature and Humidity Sensor Datasheet*.
4. Bài giảng & Tài liệu hướng dẫn Bài tập lớn môn Vi Xử Lý – Vi Điều Khiển (CO3009), Khoa KH&KTMT, Trường ĐH Bách Khoa – ĐHQG TP.HCM.
