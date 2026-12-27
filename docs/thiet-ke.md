# Hiên Gốm

## Bản chơi thử trên Mac

Bản đầu có 10 màn cho mỗi trò, chia đều cho năm chương. Người chơi có thể chọn bất kỳ màn nào. Menu chính giữ cảnh hiên nhà, nhạc nền và âm thanh sân vườn. Trong ván, cả hai trò dùng mẫu A (Sứ Nhật) đã chọn từ loạt thử nghiệm trên nhánh cục bộ `prototype/ban-choi` (commit `ed4f879`). Hộp gốm được chọn nhấc nhẹ và sáng lên. Màn hình thành tích ghi thời gian tốt nhất và số màn đã hoàn thành.

## Trải nghiệm đã thống nhất cho bản đầy đủ

- Mở bộ trò chơi từ một mục trên Batocera của Anbernic RG35XX Plus. Menu chung cho phép chọn một trong hai trò.
- Dùng tiếng Việt cho giao diện và hướng dẫn.
- Chơi ngoại tuyến với 500 màn mỗi trò, tổng cộng 1.000 màn có độ khó tăng dần. Mỗi màn có đúng một nghiệm và giải được bằng suy luận, không cần đoán. Xem [quyết định về thư viện màn](adr/0001-thu-vien-man.md).
- Bản thử Batocera dùng một mục Ports cho cả hai trò. Trình khởi chạy kiểm tra thư viện và chọn ARM64 hoặc ARM 32-bit hard-float. Chưa xác định phiên bản firmware trên máy đích và chưa thử phần cứng thật.

## Nắng & Mưa

Điền mặt trời đỏ son có vân vàng và giọt nước chàm vào bàn 4×4, 6×6 hoặc 8×8. Mỗi hàng và mỗi cột có số lượng mặt trời và giọt nước bằng nhau. Mọi khối 2×2, kể cả các khối chồng lấn, đều có cả hai loại quân. Các màn đầu chỉ có quân cố định. Về sau, đường nối liền yêu cầu hai quân giống nhau, đường nối đứt yêu cầu hai quân khác nhau.

## Vườn Đèn

Đặt đèn lồng trên bàn từ 5×5 đến 9×9. Mỗi hàng, mỗi cột và mỗi vùng chứa đúng một đèn. Hai đèn không được chạm cạnh hay chạm góc. Ở màn nâng cao, mỗi cầu nối hai ô thuộc hai vùng khác nhau. Đúng một đầu cầu phải có đèn. Mỗi vùng có màu và hoa văn riêng. Người chơi có thể đánh dấu ô đã loại trừ.

## Tiến trình và lưu game

Năm chương lần lượt là Sương Mai, Nắng Sớm, Chính Ngọ, Chiều Thu và Đêm Trăng. Mỗi chương trong bản đầy đủ có 100 màn mỗi trò, một môi trường, ánh sáng và nhạc nền riêng. Các chương mở sẵn. Thành tích mở khóa quân gốm, mặt bàn, hoa văn và huy hiệu để xem trong phòng trưng bày. Phần thưởng chỉ thay đổi hình thức. Trò chơi không có tiền tệ, quảng cáo hay đăng nhập.

Mỗi màn giữ một ván dở, kể cả lịch sử hoàn tác. Game tự lưu sau mỗi nước đi, giữ một bản dự phòng và cho phép tiếp tục từ menu chung. Người chơi có thể yêu cầu gợi ý lần lượt theo ba bước gồm chỉ ô, giải thích và điền giúp. Nếu có nước đi dẫn tới ngõ cụt, gợi ý cho phép xóa nước đó. Không giới hạn số lần hỏi.

## Bố cục

Ở khung 640×480, lưới 407×407 nằm trong khay sứ rộng 425 pixel ở bên trái. Bên phải là tên trò, số màn, kích thước bàn, đồng hồ, tiến độ đặt quân và các phím điều khiển có thể ẩn. Thanh tiến độ đếm quân đã đặt, kể cả quân cố định, và không tính dấu loại trừ. Tên chương nằm ở màn chọn màn. Menu chung có hai hộp gốm tương ứng với hai trò. Bản đầy đủ dự kiến có thêm hiệu ứng hé nắp hộp, phòng trưng bày và chuyển cảnh camera.

## Điều khiển trong ván

| Nút | Chức năng |
| --- | --- |
| D-pad | Di chuyển con trỏ, giữ để đi liên tục. Có tùy chọn đi xuyên mép bàn. |
| A | Đặt quân chính |
| B | Đặt quân thứ hai trong Nắng & Mưa hoặc đánh dấu loại trừ trong Vườn Đèn |
| X | Xóa ô |
| Y | Yêu cầu gợi ý |
| L1 / R1 | Hoàn tác / làm lại |
| L2 / R2 | Chuyển nhanh giữa các ô chưa giải |
| Start | Tạm dừng |
| Select | Xem luật chơi |

## Cài đặt ban đầu

| Tùy chọn | Mặc định |
| --- | --- |
| Báo vi phạm luật | Bật |
| Báo nước đi khác đáp án | Tắt |
| Tự đánh dấu ô bị loại | Tắt |
| Làm nổi hàng và cột đang chọn | Bật |
| Hoàn tác và làm lại | Bật |
| Gợi ý từng bước | Bật |
| Hiển thị thời gian | Bật |
| Giới hạn thời gian | Tắt |
| Rung phản hồi | Bật nếu thiết bị hỗ trợ |
| Giảm hiệu ứng chuyển động | Tắt |

Khi tắt kiểm tra lỗi, nếu người chơi điền đủ quân mà lời giải sai, chỉ thông báo chưa hoàn thành. Không chỉ ra vị trí sai. Hiệu ứng hàng đầy không tiết lộ tính đúng sai. Trong bản thử, giới hạn tùy chọn là 10 phút. Người chơi có thể tắt giới hạn và tiếp tục khi hết giờ.

## Mỹ thuật và chuyển động

Không gian thư giãn lấy cảm hứng từ thủ công Nhật Bản. Menu là mặt bàn gỗ dưới nắng chiều. Bàn chơi dùng nền giấy washi có bóng tre, gạch sứ màu ngà và quân men mờ có bóng đổ mềm. Góc nhìn gần thẳng từ trên xuống tạo cảm giác 2.5D.

- Môi trường có nắng dịch chuyển chậm, bụi sáng, bóng lá và phản chiếu nhẹ trên men gốm.
- Khi chơi, bốn góc màu son đánh dấu ô đang chọn, màu tím chỉ ô gợi ý, quân nhún nhẹ khi đặt, ô sai rung nhẹ nếu bật cảnh báo và sóng sáng chạy qua hàng vừa hoàn thành.
- Khi thắng, các ô sáng lần lượt, cánh hoa và hạt sáng bay lên rồi chuyển cảnh sang màn tiếp theo.

Mục tiêu là 60 FPS trên máy thật. Có chế độ tiết kiệm pin. Chưa đo hiệu năng trên thiết bị.

## Âm thanh

Nhạc nền piano và ambient nguyên bản. Tiếng gốm chạm nhau phản hồi thao tác, tiếng nước và chuông gió tạo không gian. Người chơi chỉnh riêng âm lượng nhạc, hiệu ứng và âm thanh môi trường.
