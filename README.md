# RTOS tối giản cho xử lý tín hiệu số trên STM32F103

Dự án mô phỏng một thiết bị lấy mẫu tín hiệu 100 lần mỗi giây. Mỗi lần lấy mẫu, thiết bị tạo một giá trị sóng sin có nhiễu, tính trung bình trượt rồi gửi cả hai giá trị qua UART. Nguồn tín hiệu nằm trong mã C++, nên người dùng có thể quan sát toàn bộ quá trình ngay trên máy tính mà không cần bo mạch hay cảm biến.

Có hai chương trình dùng chung bộ tạo tín hiệu, hàng đợi và bộ lọc trong [src/main.cpp](src/main.cpp).

| Muốn quan sát điều gì? | Chương trình | Cách chạy |
| --- | --- | --- |
| Bộ lọc biến đổi từng mẫu ra sao? | `host_sim` chạy tuần tự trên máy tính và ghi CSV ra terminal. | [Ubuntu hoặc WSL 2](#chạy-bản-host) · [Windows với MSYS2](#windows-với-msys2) |
| Ba tác vụ chia sẻ CPU và gửi dữ liệu qua USART1 thế nào? | `firmware.elf` chạy nhân RTOS trên Cortex-M3 do Renode giả lập. | [Chạy firmware bằng Renode](#chạy-firmware-bằng-renode) |
| Tín hiệu sau lọc mượt hơn và trễ bao nhiêu? | `plot_rtos.py` đọc luồng CSV từ một trong hai chương trình. | [Vẽ đồ thị trực tiếp](#vẽ-đồ-thị-trực-tiếp) |

Nếu mới bắt đầu, hãy [cài đặt](#cài-đặt) rồi chạy thử 32 mẫu với `--smoke`. Phần [Cách dự án hoạt động](#cách-dự-án-hoạt-động) giải thích từng bước tạo ra những con số này.

## Cài đặt

### Windows với WSL 2

Chọn cách này để chạy cả bản host, firmware và đồ thị trên Windows x64. WSL 2 cung cấp môi trường Ubuntu, bao gồm cổng nối tiếp ảo `/tmp/stm32_uart` mà kịch bản Renode sử dụng. Các bước dưới đây dành cho Windows 11 hoặc Windows 10 build 19044 trở lên để có hỗ trợ ứng dụng đồ họa qua WSLg. [Cài đặt WSL](https://learn.microsoft.com/en-us/windows/wsl/install) · [Ứng dụng đồ họa trên WSL](https://learn.microsoft.com/en-us/windows/wsl/tutorials/gui-apps)

**1. Mở PowerShell với quyền quản trị** (Run as administrator). Nếu đã có Ubuntu 24.04 trên WSL 2, chuyển sang bước 2.

```powershell
wsl --list --online
wsl --install -d Ubuntu-24.04
```

Khởi động lại Windows nếu được yêu cầu. Lần đầu mở Ubuntu, tạo tên người dùng và mật khẩu Linux. Dùng mật khẩu này khi Ubuntu hỏi mật khẩu cho lệnh `sudo`.

**2. Trong PowerShell**, kiểm tra cột `VERSION` của Ubuntu. Nếu thấy `1`, chạy `wsl --set-version Ubuntu-24.04 2`. Nếu bản Ubuntu của bạn có tên khác, dùng đúng tên ở cột `NAME` trong các lệnh WSL.

```powershell
wsl --list --verbose
wsl -d Ubuntu-24.04
```

**3. Trong terminal Ubuntu vừa mở**, tiếp tục ở mục [Ubuntu và WSL 2](#ubuntu-và-wsl-2). Chạy cả Renode và Python trong cùng bản Ubuntu. Khi cần terminal thứ hai, mở một tab PowerShell mới và chạy lại `wsl -d Ubuntu-24.04`.

Nếu đã có mã nguồn tại `C:\Projects\stm32_rtos_project`, đường dẫn tương ứng trong Ubuntu là `/mnt/c/Projects/stm32_rtos_project`. Bạn cũng có thể tải mã trực tiếp vào thư mục cá nhân của Linux theo hướng dẫn bên dưới. [Cách WSL ánh xạ đường dẫn](https://learn.microsoft.com/en-us/windows/wsl/filesystems)

### Ubuntu và WSL 2

Các lệnh Bash dưới đây dùng Ubuntu 24.04 x86_64. Cài trình biên dịch C++17, CMake, Ninja và Git.

```bash
sudo apt update
sudo apt install build-essential cmake ninja-build git
```

Nếu **chưa có mã nguồn**, tải dự án vào thư mục cá nhân.

```bash
cd ~
git clone https://github.com/tpanackerman/STM32-RTOS-.git stm32_rtos_project
cd ~/stm32_rtos_project
```

Nếu **đã có mã nguồn**, dùng `cd` để vào thư mục chứa `CMakeLists.txt`. Ví dụ, từ thư mục cha, chạy `cd stm32_rtos_project`. Kiểm tra vị trí trước khi tiếp tục.

```bash
ls CMakeLists.txt src/main.cpp
cmake --version
```

Các lệnh cấu hình lần đầu dùng `--fresh` của CMake 3.24 trở lên để tạo lại bộ nhớ đệm. Bước này cần thiết khi thư mục build đi kèm lưu đường dẫn từ máy khác. Bạn có thể [chạy bản host](#chạy-bản-host) ngay. Các phần về firmware và đồ thị có thêm bước cài đặt riêng.

### Windows với MSYS2

Nếu chỉ cần chạy bản host trực tiếp trên Windows x64, hãy cài [MSYS2](https://www.msys2.org/) rồi mở **MSYS2 UCRT64** từ menu Start. Chạy `pacman -Syu`. Nếu trình cập nhật yêu cầu đóng terminal, mở lại UCRT64 và chạy lại lệnh đó để hoàn tất cập nhật.

Trong **UCRT64**, cài GCC, CMake và Ninja cùng môi trường. [Hướng dẫn CMake của MSYS2](https://www.msys2.org/docs/cmake/)

```bash
pacman -S --needed git mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-cmake mingw-w64-ucrt-x86_64-ninja
```

Nếu chưa có mã nguồn, chạy hai lệnh sau. Nếu đã có, chuyển thẳng vào thư mục dự án, ví dụ `cd /c/Projects/stm32_rtos_project`.

```bash
git clone https://github.com/tpanackerman/STM32-RTOS-.git stm32_rtos_project
cd stm32_rtos_project
```

Biên dịch trong thư mục riêng cho Windows, chạy kiểm thử rồi in 32 dòng CSV.

```bash
cmake -S . -B build_win -G Ninja -DBUILD_HOST_SIM=ON
cmake --build build_win
ctest --test-dir build_win --output-on-failure
./build_win/host_sim.exe --smoke
```

Trong UCRT64, chạy `./build_win/host_sim.exe` để xem liên tục hoặc `./build_win/host_sim.exe --smoke > samples.csv` để lưu 32 mẫu. Xem [cách đọc kết quả](#đọc-kết-quả-csv) bên dưới.

Để chạy Renode với UART ảo hoặc vẽ trực tiếp qua `--stdin`, dùng [WSL 2](#windows-với-wsl-2). Công cụ vẽ dùng `select()` để đọc ống dẫn dữ liệu, trong khi Python trên Windows chỉ hỗ trợ `select()` với socket. [Tài liệu Python về select](https://docs.python.org/3/library/select.html)

## Chạy bản host

Trong terminal **Ubuntu hoặc WSL 2**, tại thư mục chứa `CMakeLists.txt`, chạy lần lượt các lệnh sau.

```bash
cmake --fresh -B build_host -G Ninja -DBUILD_HOST_SIM=ON
cmake --build build_host
ctest --test-dir build_host --output-on-failure
./build_host/host_sim --smoke
```

Cờ `BUILD_HOST_SIM=ON` chọn trình biên dịch của máy tính. Khi thành công, CTest báo `100% tests passed, 0 tests failed out of 2`.

| Bài kiểm thử | Nội dung kiểm tra |
| --- | --- |
| `host_sim_smoke` | Chạy 32 lượt tạo mẫu, đưa vào và lấy ra khỏi hai hàng đợi, lọc rồi ghi CSV. CTest kiểm tra mã thoát của chương trình. |
| `moving_average_filter` | So sánh kết quả với giá trị kỳ vọng khi cửa sổ đang đầy dần, khi thay mẫu cũ, khi có số âm và khi đầu vào chạm giới hạn `int16_t`. |

Chế độ `--smoke` bỏ qua thời gian chờ giữa các mẫu rồi tự thoát. Muốn xem dữ liệu liên tục theo chu kỳ 10 ms, chạy `./build_host/host_sim` và nhấn `Ctrl+C` để dừng.

### Đọc kết quả CSV

Mỗi dòng chứa hai số nguyên có dấu theo thứ tự `raw,filtered`. Cột trái là mẫu vừa tạo, cột phải là trung bình trượt tính đến mẫu đó. Luồng dữ liệu bắt đầu ngay bằng các con số.

```csv
103,103
486,294
802,463
791,545
```

Ở dòng đầu, bộ lọc mới nhận một mẫu nên trả về chính `103`. Ở dòng thứ hai, trung bình là `(103 + 486) / 2 = 294,5`. Phép chia số nguyên bỏ phần thập phân nên chương trình ghi `294`. Đến dòng thứ ba, bộ lọc dùng cả ba mẫu và trả về `463`.

## Chạy firmware bằng Renode

### Biên dịch cho STM32F103C8T6

Trong **Ubuntu hoặc WSL 2**, cài bộ công cụ biên dịch chéo ARM. CMake dùng [tệp cấu hình ARM](cmake/arm-none-eabi.cmake) để chọn `arm-none-eabi-gcc`, `arm-none-eabi-g++` và tập lệnh Thumb cho Cortex-M3.

```bash
sudo apt install gcc-arm-none-eabi libstdc++-arm-none-eabi-dev libnewlib-arm-none-eabi
cmake --fresh -B build_stm32 -G Ninja -DCMAKE_TOOLCHAIN_FILE=cmake/arm-none-eabi.cmake
cmake --build build_stm32
arm-none-eabi-size build_stm32/firmware.elf
```

Hai kịch bản Renode đều nạp `build_stm32/firmware.elf`. Giữ tên thư mục này để Renode tìm được firmware.

Ví dụ với ARM GCC 13.2.1, lệnh `size` trả về `text = 4108`, `data = 4`, `bss = 2360` (byte). Dựa vào [cách bố trí bộ nhớ](stm32f103c8t6.ld), có thể đọc kết quả như sau.

| Vùng nhớ | Cách tính | Dung lượng của bản build ví dụ |
| --- | --- | --- |
| Flash | `text + data` gồm mã, hằng và giá trị khởi tạo | 4.112 byte trên 64 KiB |
| RAM tĩnh | `data + bss` gồm biến toàn cục và các ngăn xếp cấp phát tĩnh | 2.364 byte trên 20 KiB |

Phần `data` xuất hiện ở cả hai phép tính vì firmware lưu giá trị ban đầu trong Flash rồi sao chép sang RAM khi khởi động. Mức RAM tĩnh chưa tính phần ngăn xếp chính dùng khi xử lý ngắt.

### Kiểm tra UART trong 3 giây

Cài gói Renode dành cho Ubuntu x86_64 có sẵn trong thư mục dự án. Dùng `apt` để cài kèm các thư viện phụ thuộc, trong đó có .NET Runtime 10.

```bash
sudo apt install ./renode_1.17.1_amd64.deb
renode --disable-xwt --console sim/verify.resc
head build_stm32/uart_verify.log
wc -l build_stm32/uart_verify.log
```

[Kịch bản kiểm tra](sim/verify.resc) khởi tạo STM32F103, nạp ELF, ghi dữ liệu USART1 vào tệp rồi tự thoát sau 3 giây giả lập. Với chu kỳ 10 ms, bạn sẽ thấy khoảng 300 dòng. Một lần chạy với cấu hình mặc định cho 301 dòng vì tác vụ tạo mẫu đầu tiên ngay khi khởi động.

Nếu đã biên dịch cả hai bản, dùng Bash để đối chiếu 32 mẫu đầu tiên.

```bash
diff -u <(./build_host/host_sim --smoke) <(head -n 32 build_stm32/uart_verify.log)
```

Khi hai kết quả trùng nhau, `diff` kết thúc với mã 0 và màn hình không hiện dòng khác biệt. Phép đối chiếu này kiểm tra giá trị và thứ tự mẫu. CSV chỉ có hai cột, nên muốn đo chính xác thời gian giữa các lần truyền cần thêm dấu thời gian.

## Vẽ đồ thị trực tiếp

Trong **Ubuntu có giao diện đồ họa hoặc WSL 2 có WSLg**, tạo môi trường Python riêng cho máy hiện tại. Chỉ cần thực hiện một lần trong thư mục dự án.

```bash
sudo apt install python3-venv python3-tk
python3 -m venv .venv-plot
.venv-plot/bin/python -m pip install matplotlib pyserial
```

**Đọc từ bản host** bằng cách truyền đầu ra của chương trình vào đầu vào chuẩn của Python.

```bash
./build_host/host_sim | .venv-plot/bin/python tools/plot_rtos.py --stdin
```

**Đọc từ firmware** bằng cách mở hai terminal Ubuntu trong cùng thư mục dự án. Ở terminal thứ nhất, chạy [kịch bản mô phỏng liên tục](sim/run_demo.resc) và để Renode hoạt động.

```bash
renode --disable-xwt --console sim/run_demo.resc
```

Ở terminal thứ hai, vào thư mục dự án, kiểm tra cổng ảo rồi mở đồ thị. Nếu đã tải mã vào thư mục cá nhân theo hướng dẫn, dùng `cd ~/stm32_rtos_project`.

```bash
ls -l /tmp/stm32_uart
.venv-plot/bin/python tools/plot_rtos.py --port /tmp/stm32_uart
```

Đường đỏ nhạt biểu diễn `raw`, đường xanh biểu diễn `filtered`. Hãy nhìn các đỉnh sóng để thấy đường xanh mượt hơn, biên độ nhỏ hơn và đạt đỉnh muộn hơn. [Công cụ vẽ](tools/plot_rtos.py) giữ 500 mẫu gần nhất và tính trục thời gian theo tốc độ 100 mẫu/giây, tương ứng cửa sổ 5 giây.

Đóng cửa sổ đồ thị khi xem xong. Nếu đang chạy firmware, gõ `quit` tại cửa sổ Renode để dừng mô phỏng.

## Tổng quan về dự án

### Từ nguồn tín hiệu đến UART

```mermaid
flowchart LR
    A["Task_Acquire<br/>Tạo mẫu mỗi 10 ms"] -->|"raw_queue"| B["Task_DSP<br/>Trung bình 8 mẫu"]
    B -->|"tx_queue"| C["Task_Telemetry<br/>Định dạng CSV"]
    C --> D["USART1"]
    D --> E["Tệp log hoặc UART ảo"]
```

1. **Tạo tín hiệu.** Hàm `next_sample()` đọc lần lượt 20 giá trị của một chu kỳ sin có biên độ 1.000. Mỗi mẫu cách nhau 10 ms nên một chu kỳ dài 200 ms, tương ứng 5 Hz. Một thanh ghi dịch hồi tiếp tuyến tính (LFSR) 16 bit tạo nhiễu giả ngẫu nhiên từ −250 đến +250. Giá trị khởi tạo cố định `0xACE1` giúp tái hiện cùng chuỗi mẫu mỗi lần chạy.
2. **Lọc tín hiệu.** `Task_DSP` lấy một số nguyên 16 bit từ `raw_queue`, cập nhật bộ lọc và ghép mẫu gốc với kết quả trong một `TelemetryPacket`. Việc gửi chung hai giá trị giúp mỗi dòng CSV giữ đúng cặp mẫu.
3. **Truyền dữ liệu.** `Task_Telemetry` lấy gói từ `tx_queue`, chuyển hai số thành ký tự thập phân và thêm dấu phẩy cùng ký tự xuống dòng. [Trình điều khiển UART](src/hal/uart.c) chờ thanh ghi truyền sẵn sàng trước khi ghi từng ký tự. USART1 dùng PA9 (TX), PA10 (RX), 115200 baud, 8 bit dữ liệu, không parity và 1 bit dừng.

### Độ trễ sau lọc tín hiệu

[Bộ lọc trung bình trượt](src/dsp/filter.hpp) giữ tối đa 8 mẫu trong một mảng vòng. Mỗi lần cập nhật, bộ lọc trừ mẫu sắp bị thay khỏi tổng, ghi mẫu mới vào ô đó, cộng mẫu mới rồi dịch chỉ số sang ô kế tiếp. Tổng được lưu bằng `int64_t`. Số phép cộng và trừ mỗi lần cập nhật là cố định dù tăng kích thước cửa sổ.

| Lần cập nhật | Mẫu vừa nhận | Các mẫu tham gia tính trung bình | Kết quả nguyên |
| --- | ---: | --- | ---: |
| 1 | 103 | Mẫu 1 | 103 |
| 2 | 486 | Mẫu 1–2 | 294 |
| 8 | 820 | Mẫu 1–8, tổng 5.710 | 713 |
| 9 | 719 | Mẫu 2–9, tổng mới bằng 5.710 − 103 + 719 = 6.326 | 790 |

Khi cửa sổ đầy, mỗi kết quả kết hợp mẫu hiện tại với 7 mẫu trước. Tâm của cửa sổ nằm cách mẫu mới nhất 3,5 chu kỳ lấy mẫu, tương đương khoảng **35 ms**. Điều này giải thích độ trễ của thành phần sin sau lọc. Tăng số mẫu giúp làm mượt các dao động nhanh nhưng cũng làm tăng độ trễ và có thể làm giảm biên độ sóng cần quan sát.

### Nhân RTOS chuyển giữa các tác vụ như thế nào?

1. [Mã khởi động](src/hal/startup.c) thiết lập bảng vector ngắt, chép `.data` từ Flash sang RAM, đưa `.bss` về 0 và gọi các hàm khởi tạo C++ trước khi vào `main()`.
2. `main()` khởi tạo UART với xung HSI 8 MHz, đăng ký ba tác vụ rồi gọi `rtos_start()`. [Cấu hình nhân](src/kernel/rtos.h) dành sẵn tối đa 4 ngăn xếp tác vụ, mỗi ngăn 512 byte. Mỗi tác vụ có một bản ghi chứa con trỏ ngăn xếp, số tick cần ngủ và cờ hoạt động.
3. **SysTick** tạo ngắt mỗi 1 ms. Mỗi ngắt giảm bộ đếm ngủ của các tác vụ đang chờ và yêu cầu chuyển ngữ cảnh. Khi `Task_Acquire` gọi `rtos_delay_ms(10)`, nó nhường CPU ngay và đủ điều kiện chạy lại sau 10 tick.
4. **PendSV** lưu các thanh ghi R4–R11 của tác vụ hiện tại. Hàm `select_task()` duyệt vòng tròn từ vị trí kế tiếp và chọn tác vụ còn hoạt động có bộ đếm ngủ bằng 0. PendSV khôi phục ngăn xếp và thanh ghi để tác vụ được chọn tiếp tục thực thi. Khi mọi tác vụ đều chờ, tác vụ rỗi dùng lệnh `WFI` để chờ ngắt. [Mã bộ lập lịch](src/kernel/rtos.c)

### Khi một tác vụ xử lý chậm

Mỗi [hàng đợi FIFO](src/kernel/queue.hpp) chứa tối đa 8 phần tử. Trên STM32, thao tác thêm và lấy phần tử tạm khóa ngắt rồi khôi phục trạng thái ngắt trước đó. Trên máy tính, hàng đợi dùng `std::mutex`.

| Tình huống trong firmware | Hành vi |
| --- | --- |
| Hàng đợi đầu vào của DSP hoặc UART đang rỗng | Tác vụ đọc ngủ 1 tick rồi thử lại để nhường CPU. |
| `tx_queue` đầy | DSP giữ gói vừa lọc, ngủ 1 tick rồi thử gửi lại. |
| `raw_queue` đầy | Tác vụ lấy mẫu bỏ mẫu mới và tiếp tục chu kỳ 10 ms. |

Nếu UART chậm kéo dài, `tx_queue` có thể đầy trước, khiến DSP phải chờ. Trong lúc đó, `raw_queue` tiếp tục nhận mẫu và cũng có thể đầy. Đây là lý do tốc độ truyền dữ liệu có thể ảnh hưởng đến số mẫu nhận được trên đồ thị.

### Thử thay đổi cấu hình

Để quan sát rõ đánh đổi giữa độ mượt và độ trễ, đổi `MovingAverageFilter<8> filter` thành `MovingAverageFilter<4> filter` trong [src/main.cpp](src/main.cpp). Biên dịch lại bằng `cmake --build build_host` rồi mở lại đồ thị. Khi cửa sổ đầy, độ trễ của thành phần sin giảm từ khoảng 35 ms xuống 15 ms. Để thử cùng thay đổi trên firmware, chạy `cmake --build build_stm32` và khởi động lại Renode.

Nếu thay `sample_period_ms`, cập nhật cả `SAMPLE_RATE_HZ` trong [tools/plot_rtos.py](tools/plot_rtos.py) theo công thức `1000 / sample_period_ms`. Bảng sin vẫn có 20 phần tử nên tần số sóng cũng thay đổi theo tốc độ lấy mẫu.

## Xử lý lỗi thường gặp

| Hiện tượng | Cách kiểm tra và xử lý |
| --- | --- |
| CMake báo `CMakeCache.txt ... is different` | Chạy lại lệnh cấu hình có `--fresh` cho đúng thư mục build. Kiểm tra `cmake --version` nếu CMake chưa nhận tùy chọn này. |
| Renode báo thiếu `firmware.elf` | Kiểm tra `ls build_stm32/firmware.elf` và biên dịch lại bản STM32 trước khi chạy kịch bản. |
| Renode cảnh báo về `RCC_CR` hoặc địa chỉ `0x40021000` | [Mô hình STM32F103](sim/stm32f103_hsi.repl) dùng giá trị đọc cố định cho thanh ghi trạng thái HSI. Kiểm tra các dòng CSV mới trong log để xác nhận firmware đã chạy. |
| Python báo thiếu `serial` hoặc `matplotlib` | Cài lại bằng `.venv-plot/bin/python -m pip install matplotlib pyserial` và dùng chính trình thông dịch đó để chạy công cụ. |
| Không tìm thấy `/tmp/stm32_uart` | Chạy `sim/run_demo.resc` và giữ Renode mở. Kịch bản `sim/verify.resc` ghi ra tệp rồi thoát. Trên WSL, kiểm tra cả hai terminal cùng dùng một bản Ubuntu. |
| WSL không hiện cửa sổ đồ thị | Thử `.venv-plot/bin/python -m tkinter`. Nếu thiếu Tk, cài `python3-tk`. Nếu lỗi kết nối màn hình, kiểm tra WSL 2 và chạy `wsl --update` trong PowerShell. Trong lúc đó có thể xem CSV bằng `--smoke`. |
