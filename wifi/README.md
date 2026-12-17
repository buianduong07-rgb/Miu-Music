# Miu Music qua Wi-Fi

1. Bật máy tính và bo trên cùng mạng Wi-Fi. Nhấp đúp **Miu Music.cmd** trong thư mục dự án. Trang quản lý nằm tại http://127.0.0.1:18473/ trên máy tính này.
2. Chọn **Thêm nhạc → Chọn tệp từ máy** rồi chọn một hay nhiều MP3. Hoặc dán liên kết MP3 trực tiếp nếu máy chủ cho phép trình duyệt tải. Các trang nghe nhạc, video và luồng radio vô hạn không phải là tệp MP3.
3. Chờ dòng **Miu đã kết nối** và số bài đã đồng bộ. Khi Miu đang chờ, giữ màn hình một giây, thả tay và chạm **Web** ở hàng dưới. Chạm tên bài để phát. Dùng mũi tên lên và xuống ở đầu danh sách để đổi trang. Tên trên bo được bỏ dấu để vừa phông chữ.
4. Chờ web báo **Đã lưu trên bo** để nghe khi máy tính tắt. Với các bài chưa lưu, mở **Miu Music.cmd** để phát qua mạng nội bộ.

Web lưu tối đa 60 bài, 48 MB mỗi bài, tại `wifi/library`. Tệp trùng nội dung chỉ lưu một lần. Khi bo đang chờ và còn chỗ, bản MP3 mono 32 kb/giây được ghi vào flash. Bài vượt dung lượng còn lại có thể phát trực tiếp từ máy tính.

Dịch vụ dùng Node.js, chỉ mở trang quản lý trên máy tính này. Bo dùng UDP và TCP 18474. Máy tính và bo xác thực qua HMAC, âm thanh không mã hóa, nên dùng Wi-Fi tin cậy. Giữ riêng wifi/key.h và bản firmware đã ghép cặp. Không đăng thư mục thư viện hoặc các tệp này lên mạng.

Mã firmware hiện tại và hướng dẫn build được liên kết trong [README của dự án](../README.md).
