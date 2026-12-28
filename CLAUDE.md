# ez-band

Đồ án môn "Trí tuệ nhân tạo trên vạn vật" (AIoT): điều khiển thiết bị bằng cử chỉ cổ tay.
Người dùng đeo vòng tay (ESP32 + MPU6050), làm cử chỉ, thiết bị phản hồi (phát/dừng, tua, âm lượng, chuyển video).
Slide trình bày là nguồn mô tả yêu cầu; file nằm trong `docs/` khi được thêm vào.

> Trạng thái: mới chốt kiến trúc, **chưa có code**. Các thư mục dưới đây là kế hoạch, tạo dần khi làm.
> Ngôn ngữ trao đổi và tài liệu: tiếng Việt. Tên file, topic, nhãn trong code: tiếng Anh.

## Luồng tổng thể

```
band (ESP32+MPU6050) --WiFi/MQTT--> hub (Raspberry Pi) --MQTT/BT/IR--> thiết bị đầu ra
  nhận diện cử chỉ tại chỗ           Mosquitto + Node-RED               laptop, điện thoại, TV...
  chỉ gửi tên cử chỉ                 quản lý thiết bị, định tuyến       nhận lệnh chuẩn
```

Nguyên tắc: vòng tay chỉ biết **cử chỉ**; thiết bị chỉ biết **lệnh chuẩn**; hub là nơi duy nhất biết ánh xạ giữa hai thứ đó và biết thiết bị nào đang có mặt. Thêm thiết bị mới không được phải sửa `band/`.

## Cấu trúc thư mục

| Thư mục | Vai trò | Chạy ở đâu |
|---|---|---|
| `libs/` | Dùng chung. `libs/protocol.json` là **nguồn duy nhất** cho nhãn cử chỉ, lệnh chuẩn, topic MQTT, schema tin nhắn | mọi nơi (đọc) |
| `band/` | Firmware ESP32 (PlatformIO, C++) | vòng tay |
| `hub/` | Flow Node-RED (`flows.json`), sổ thiết bị (`devices.json`), `drivers/` cho thiết bị không chạy được code | Raspberry Pi |
| `edge/` | Agent chung cho thiết bị đầu ra chạy được code (`agent.py`, `plugins/`, ví dụ `media_keys` cho laptop) | laptop, máy khác |
| `ml/` | Thu dữ liệu, baseline (luật ngưỡng, Random Forest), đánh giá (confusion matrix, người ngoài tập train) | PC, **không lên Pi** |
| `docs/` | Tài liệu, slide | - |

## Hợp đồng (`libs/protocol.json`)

- **Cử chỉ** (8 lớp, cũng là 8 nhãn của model):
  `shake, wave2, flick_left, flick_right, flick_up, flick_down, circle, idle`
- **Lệnh chuẩn:** `play_pause, seek_fwd, seek_back, vol_up, vol_down, next`
- **Ánh xạ cử chỉ -> lệnh** nằm ở hub, không nằm trong firmware:
  `wave2 -> play_pause`, `flick_right/left -> seek_fwd/back`, `flick_up/down -> vol_up/down`, `circle -> next`.
  `shake` chỉ đổi trạng thái khóa/nghe trên vòng, không đi tới hub. `idle` không bao giờ gửi.
- **Topic MQTT:**
  - `ezband/cmd`: vòng -> hub. Payload `{"gesture","conf","ts"}`.
  - `ezband/state`: vòng báo `LOCKED` / `LISTENING`.
  - `ezband/dev/<id>/hello` (retained): thiết bị đăng ký `{"id","type","name","caps":[lệnh chuẩn...]}`.
  - `ezband/dev/<id>/status`: `online`/`offline`; thiết bị đặt `offline` làm Last Will.
  - `ezband/dev/<id>/cmd`: hub -> thiết bị, một lệnh chuẩn.

Đổi nhãn, lệnh hay topic thì sửa `libs/protocol.json` trước, rồi cập nhật các phần đọc nó.

## band (firmware)

- MPU6050 qua I2C: gia tốc 3 trục + tốc độ xoay 3 trục = 6 kênh, 100 Hz.
- Cửa sổ trượt 1,5 s, cứ 0,2 s chạy suy luận một lần (1D-CNN nhỏ, train bằng Edge Impulse, xuất thành thư viện chạy trên ESP32).
- Chỉ gửi khi độ tin cậy **> 0,85**; sau khi gửi xóa bộ đệm để một động tác không bị tính hai lần.
- Máy trạng thái chạy **trên vòng**: `LOCKED` (bỏ qua mọi cử chỉ, chỉ chờ `shake`) <-> `LISTENING`. Tự khóa sau **7 giây** không có lệnh (giá trị ban đầu, sẽ chỉnh khi thử thực tế). Rung hoặc LED báo trạng thái.
- Không gửi dữ liệu thô qua mạng (tiết kiệm pin, giảm độ trễ).

## hub (Raspberry Pi: 16GB microSD, 4GB RAM)

- Mosquitto làm MQTT broker; Node-RED (đã cài sẵn) làm bộ định tuyến. Không viết dịch vụ Python riêng cho hub nếu Node-RED làm được.
- **Sổ thiết bị:** nghe `hello`/`status`, lưu `devices.json`; thêm thiết bị không cần sửa flow.
- **Thiết bị đích:** trường `active`, chọn tay trên Dashboard Node-RED (cách chọn bằng cử chỉ để sau).
- **Lọc theo khả năng:** chỉ gửi lệnh có trong `caps` của thiết bị; lệnh không hỗ trợ thì bỏ qua và ghi log.
- **Hai loại thiết bị, một định dạng đăng ký:**
  - thiết bị chạy được code (laptop...): `edge/agent.py` tự đăng ký;
  - thiết bị không chạy được code: `hub/drivers/` đăng ký thay (điện thoại qua Bluetooth HID, TV qua hồng ngoại hoặc HDMI-CEC). Phần TV chưa kiểm chứng, phụ thuộc hãng TV.
- Tài nguyên Pi hạn chế: không train model, không lưu dữ liệu thô trên Pi, ưu tiên thư viện nhẹ.

## ml

- Dữ liệu tự thu theo người và theo lớp; lớp `idle` gồm gõ phím, cầm ly, gãi đầu...
- So sánh CNN với luật ngưỡng và Random Forest để chứng minh CNN đáng dùng.
- Chỉ số cần đo: độ chính xác, độ trễ, số lần kích hoạt nhầm, và kết quả với người không có trong dữ liệu train.
- Cặp `wave2` và `flick_*` dễ lẫn: kiểm tra bằng confusion matrix, đổi cử chỉ nếu lẫn nhiều.
- Dữ liệu thô không commit vào git (để ngoài repo hoặc git-lfs).

## Quy ước làm việc

- Phân công dự kiến: Vinh làm `band/` + `ml/`; Trung làm `hub/` + `edge/`. Hai bên chỉ gặp nhau ở `libs/protocol.json`.
- Có thể test `hub/` và `edge/` không cần phần cứng bằng một script giả lập vòng tay publish `ezband/cmd`.
- Giữ repo nhỏ: không commit file nhị phân lớn, dữ liệu thô, hay build output.
- Chưa tạo thư mục hoặc file nào ngoài những gì đang cần; cập nhật bảng "Cấu trúc thư mục" khi thực tế khác kế hoạch.
