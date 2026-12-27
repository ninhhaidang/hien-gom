HIÊN GỐM • BATOCERA PORTS • ANBERNIC RG35XX PLUS

Bản chơi thử Sứ Nhật gồm 10 màn Nắng & Mưa và 10 màn Vườn Đèn.
Chạy ngoại tuyến. Không cần PortMaster. Không ghi đè firmware.

CÀI ĐẶT
1. Giải nén ZIP trên máy tính.
2. Mở phân vùng SHARE chứa thư mục roms. Nếu Mac không đọc được thẻ,
   bật Wi-Fi và dùng Finder > Go > Connect to Server (Cmd+K) để mở
   smb://batocera.local/share hoặc smb://<IP-của-máy>/share.
3. Chép cả Hien Gom.sh và thư mục hiengom từ roms/ports trong gói vào
   roms/ports trên SHARE. Giữ hai mục cùng cấp, không thay cả thư mục roms.
   Nếu chép qua thẻ, tháo thẻ an toàn rồi lắp lại khi máy đã tắt.
4. Trong Batocera chọn Start > Game Settings > Update Gamelists hoặc
   khởi động lại. Vào Ports > Hien Gom. Nếu được hỏi, nhấn rồi thả từng
   nút để hoàn tất gán phím riêng cho game.

ĐIỀU KHIỂN
D-pad chọn ô. A đặt mặt trời hoặc đèn. B đặt giọt nước hoặc dấu loại trừ.
X xóa. Y gợi ý ba bước. L1/R1 hoàn tác/làm lại. L2/R2 chuyển ô trống.
Select xem luật. Start tạm dừng. Để thoát, về hiên, bấm B rồi A.
Ở Cài đặt, bật Tiết kiệm pin để giới hạn 30 khung hình/giây.

DỮ LIỆU VÀ XỬ LÝ SỰ CỐ
- Lưu tự động, bản dự phòng, cấu hình tay cầm và launch.log nằm tại
  SHARE/saves/hien-gom. Nếu đường dẫn này không ghi được, xem thư mục
  roms/ports/hiengom/saves. Giữ thư mục lưu khi cập nhật hoặc gỡ game.
- Sai nút hoặc không điều khiển được: tạo tệp trống remap.txt trong
  roms/ports/hiengom, mở lại, gán đủ nút rồi xóa remap.txt.
- Lỗi đồ họa: tạo tệp trống software.txt cùng vị trí để thử kết xuất
  bằng CPU. Xóa tệp này để trở lại chế độ tự động.
- Nếu game quay về menu, kiểm tra launch.log. Nếu không có log, kiểm tra
  vị trí hai mục và quyền thực thi của Hien Gom.sh trên phân vùng Linux.
- Gói tự thử ARM64 rồi ARM 32-bit hard-float. Yêu cầu firmware Linux
  glibc 2.36 trở lên và SDL2 từ 2.0.18 với trình điều khiển phù hợp.
  Đã kiểm thử phần mềm trên Linux ARM. Chưa xác nhận trên thiết bị thật.

THÀNH PHẦN
This software uses the FreeType project (https://freetype.org/) and SDL2_ttf.
See hiengom/licenses and hiengom/assets/fonts for third-party notices.
