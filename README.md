# Hiên Gốm

Bản chơi thử tiếng Việt cho Mac Apple Silicon và Batocera trên RG35XX Plus. Chọn **Nắng & Mưa** để cân bằng hai loại quân hoặc **Vườn Đèn** để đặt đèn theo vùng. Mỗi trò có 10 màn ngoại tuyến, mở sẵn theo năm chương. Nhấn Tab trong ván để xem luật.

## Batocera trên RG35XX Plus

Giải nén `dist/HienGom-Batocera-RG35XX-Plus.zip`. Chép cả `Hien Gom.sh` và thư mục `hiengom` vào `SHARE/roms/ports/`. Cập nhật danh sách trò chơi, rồi mở **Ports → Hien Gom**. Xem [cách cài và khắc phục sự cố](tools/batocera/README.txt).

Để tạo gói trên Mac, cần Docker đang chạy và hỗ trợ cả `linux/arm64` lẫn `linux/arm/v7`, Python 3, curl, tar, unzip và ImageMagick 7. Chạy từ thư mục gốc của dự án.

```sh
python3 tools/package_batocera.py
```

Quá trình đóng gói tải SDL2_ttf 2.20.2 với mã kiểm tra cố định, biên dịch hai bản Linux ARM, thu nhỏ ảnh cho màn hình 640×480 và chạy kiểm thử trên ZIP đã giải nén. Gói dùng SDL2 của firmware để giao tiếp với màn hình, âm thanh và tay cầm. Hai bản cần glibc từ 2.36 và SDL2 từ 2.0.18. Kiểm thử tự động dùng trình điều khiển hình ảnh và âm thanh giả lập cùng tay cầm SDL ảo. Cần kiểm chứng đầu ra trên thiết bị thật.

## Chơi trên Mac

Mở ứng dụng `Hiên Gốm.app` trong thư mục `dist` sau khi đóng gói. Bản thử ký cục bộ, chưa công chứng để phát hành qua Apple. Dữ liệu ván chơi nằm trong thư mục Application Support do SDL quản lý, tách khỏi ứng dụng. Mỗi lần ghi giữ lại bản trước trong `game.sav.bak`.

| Bàn phím | Tay cầm SDL | Thao tác |
| --- | --- | --- |
| Mũi tên | D-pad | Di chuyển |
| Enter hoặc A | A | Chọn, đặt mặt trời hoặc đèn |
| B | B | Đặt giọt nước, đánh dấu loại trừ, trở về trong menu |
| X | X | Xóa ô |
| Y | Y | Lần lượt chỉ ô, giải thích, điền hoặc xóa giúp |
| Z / R | L1 / R1 | Hoàn tác / làm lại |
| Q / E | L2 / R2 | Ô trống trước / sau hoặc đổi trang cài đặt |
| Tab | Select | Xem luật |
| Esc | Start trong ván | Tạm dừng hoặc quay lại |
| F | | Toàn màn hình |

Bấm chuột trái hoặc phải trên ô tương ứng với A hoặc B. Bấm lại cùng loại quân để xóa. Cuộn chuột để chuyển giữa các ô trống. Trên biểu tượng mũi tên cong, bấm trái để hoàn tác hoặc bấm phải để làm lại. Dùng các phím điều hướng trong Cài đặt để chọn mục và đổi giá trị.

## Biên dịch và kiểm thử

Cần C++17, CMake, pkg-config, SDL2 từ 2.0.18, SDL2_ttf, libpng và Python 3. Bản Mac sử dụng Xcode Command Line Tools và thư viện Homebrew.

```sh
brew install cmake pkgconf sdl2 sdl2_ttf libpng
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
python3 tools/levels.py --check
python3 tools/package_mac.py
open "dist/Hiên Gốm.app"
```

Bước CTest chạy các luật, khôi phục bản lưu và chơi hết 20 màn bằng gợi ý, đồng thời xuất ảnh kiểm tra cùng biểu tượng ứng dụng vào `build`. Bước đóng gói gom các thư viện, ký cục bộ rồi chạy lại ứng dụng từ thư mục tạm. Chỉ thư mục `dist` chứa bản đóng gói.

`python3 tools/levels.py --check` tạo lại đề với hạt giống cố định, đếm nghiệm độc lập, kiểm tra chuỗi suy luận và so với dữ liệu đi kèm. Bỏ `--check` để ghi lại dữ liệu màn.

## Tài liệu và tài nguyên

- [Thiết kế và phạm vi bản thử](docs/thiet-ke.md)
- [Thuật ngữ](CONTEXT.md)
- Phông Nunito và bản tùy biến từ Lora mang tên HienSerif. Xem giấy phép [Nunito](assets/fonts/nunito-OFL.txt) và [Lora](assets/fonts/lora-OFL.txt).
- Giao diện Sứ Nhật dùng [Be Vietnam Pro](assets/fonts/OFL-BeVietnamPro.txt) và [Newsreader](assets/fonts/OFL-Newsreader.txt).
- Minh họa được tạo riêng với ImageGen. Nhạc piano, tiếng sân vườn và tiếng gốm được tạo riêng với Sound, chuyển thành WAV mono 32 kHz và làm mờ âm ở hai đầu.
