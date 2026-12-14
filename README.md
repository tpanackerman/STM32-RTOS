# RTOS tối giản và bộ lọc tín hiệu trên STM32F103

Dự án minh họa cách ba tác vụ phối hợp để tạo, lọc và truyền tín hiệu trên STM32F103C8T6 (ARM Cortex-M3, 64 KiB Flash, 20 KiB RAM). Bạn có thể chạy bản Linux để xem kết quả của bộ lọc trong terminal, hoặc chạy firmware bằng Renode để quan sát các tác vụ RTOS gửi dữ liệu qua UART ảo.

| Tác vụ trong firmware | Chức năng |
| --- | --- |
| `Task_Acquire` | Tạo một mẫu sóng sin 5 Hz có nhiễu sau mỗi 10 ms (100 mẫu/giây) và đưa vào hàng đợi. |
| `Task_DSP` | Tính trung bình trượt trên 8 mẫu gần nhất. Khi chưa đủ 8 mẫu, bộ lọc lấy trung bình các mẫu đã nhận. |
| `Task_Telemetry` | Gửi từng cặp giá trị gốc và đã lọc qua USART1 ở 115200 baud, định dạng CSV `raw,filtered`. |

Nhân RTOS dùng SysTick để đếm thời gian và PendSV để chuyển ngữ cảnh. Các tác vụ trao đổi dữ liệu qua hàng đợi cấp phát tĩnh. Bản Linux chạy tuần tự cùng bộ tạo mẫu và bộ lọc, rồi ghi CSV ra đầu ra chuẩn.

## Cài đặt

Các lệnh dưới đây dành cho Ubuntu 24.04 x86_64. Từ thư mục chứa `stm32_rtos_project`, chuyển vào thư mục dự án. Thực hiện các bước tiếp theo tại đây.

```bash
cd stm32_rtos_project
sudo apt update
sudo apt install build-essential cmake ninja-build
```

Để biên dịch firmware và chạy trên Renode, cài thêm bộ công cụ ARM và gói Renode đi kèm dự án.

```bash
sudo apt install gcc-arm-none-eabi libstdc++-arm-none-eabi-dev libnewlib-arm-none-eabi
sudo apt install ./renode_1.17.1_amd64.deb
```

## Chạy nhanh trên Linux

```bash
cmake --fresh -B build_host -G Ninja -DBUILD_HOST_SIM=ON
cmake --build build_host
ctest --test-dir build_host --output-on-failure
./build_host/host_sim --smoke
```

CTest chạy hai bài kiểm thử, `host_sim_smoke` và `moving_average_filter`. Lệnh `--smoke` in 32 dòng CSV rồi thoát. Ba dòng đầu cho thấy cách đọc kết quả. Ví dụ, ở dòng thứ hai, `486` là mẫu mới và `294` là trung bình nguyên của hai mẫu đầu.

```csv
103,103
486,294
802,463
```

Để xem dữ liệu liên tục, chạy `./build_host/host_sim`. Nhấn `Ctrl+C` để dừng. Tùy chọn CMake `--fresh` (từ phiên bản 3.24) tạo lại bộ nhớ đệm cho đúng đường dẫn của bản mã nguồn hiện tại. Sau lần cấu hình đầu tiên, chỉ cần chạy lại `cmake --build build_host` khi sửa mã.

## Chạy firmware STM32 trên Renode

Biên dịch firmware vào `build_stm32`. Các kịch bản Renode trong `sim/` nạp tệp ELF từ chính thư mục này.

```bash
cmake --fresh -B build_stm32 -G Ninja -DCMAKE_TOOLCHAIN_FILE=cmake/arm-none-eabi.cmake
cmake --build build_stm32
arm-none-eabi-size build_stm32/firmware.elf
```

Để kiểm tra UART ngay trong terminal, chạy mô phỏng trong 3 giây thời gian giả lập. Renode tự thoát và ghi các cặp `raw,filtered` vào tệp log.

```bash
renode --disable-xwt --console sim/verify.resc
head build_stm32/uart_verify.log
```

## Vẽ tín hiệu theo thời gian thực

Trên máy có giao diện đồ họa, cài môi trường Python riêng cho công cụ vẽ.

```bash
sudo apt install python3-venv python3-tk
python3 -m venv .venv-plot
.venv-plot/bin/python -m pip install matplotlib pyserial
```

**Từ bản Linux**, truyền trực tiếp luồng CSV vào công cụ vẽ.

```bash
./build_host/host_sim | .venv-plot/bin/python tools/plot_rtos.py --stdin
```

**Từ firmware**, mở hai terminal trong `stm32_rtos_project`. Ở terminal thứ nhất, khởi động Renode để tạo cổng UART ảo `/tmp/stm32_uart`.

```bash
renode --disable-xwt --console sim/run_demo.resc
```

Ở terminal thứ hai, đọc tín hiệu từ cổng vừa tạo.

```bash
.venv-plot/bin/python tools/plot_rtos.py --port /tmp/stm32_uart
```

Đồ thị hiển thị hai đường `raw` và `filtered` trong cửa sổ 5 giây gần nhất. Đóng cửa sổ đồ thị khi xem xong. Nếu đang chạy Renode, gõ `quit` tại terminal thứ nhất để kết thúc mô phỏng.
