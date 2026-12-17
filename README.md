# Miu Music cho ES3C28P

Bản firmware giữ thao tác nhấn giữ màn hình và lệnh **“Miu ơi, phát nhạc”** để mở trình phát. Nhạc đã lưu trong flash vẫn phát được khi máy tính tắt.

## Chạy thư viện web

1. Cài Node.js và FFmpeg có bộ mã hóa MP3. FFmpeg cần có trên `PATH` hoặc được trỏ bằng biến môi trường `MIU_FFMPEG`.
2. Với bo đã ghép cặp, dùng lại tệp `wifi/key.h` từ máy đã ghép cặp. Khi xây dựng cho bo mới, chạy `node wifi/create-key.cjs` để tạo khóa cục bộ trước khi chuẩn bị firmware.
3. Trên Windows, mở `Miu Music.cmd`. Web chạy tại [127.0.0.1:18473](http://127.0.0.1:18473/).
4. Thêm MP3 và đợi web báo **Đã lưu trên bo** để nghe bài đó ngoại tuyến. Nhạc gốc vẫn nằm trong thư viện trên máy.

## Dựng firmware

Firmware dùng ESP-IDF 5.5.1, bo ESP32-S3 ES3C28P và bảng phân vùng flash 16 MB. Mã của Miu Music được áp dụng lên bản [Xiaozhi ESP32 Việt Nam tại commit a115336](https://github.com/TienHuyIoT/xiaozhi-esp32_vietnam/tree/a1153367d186ab924efa5cbeb17d884a90af0b97). Giấy phép upstream nằm trong `LICENSE`.

```powershell
git clone https://github.com/TienHuyIoT/xiaozhi-esp32_vietnam.git
git -C xiaozhi-esp32_vietnam checkout a1153367d186ab924efa5cbeb17d884a90af0b97
pwsh -File ./Prepare-MiuFirmware.ps1 -SourceDirectory ./xiaozhi-esp32_vietnam
Set-Location ./xiaozhi-esp32_vietnam
idf.py build
```

Ảnh ứng dụng tạo ra ở `build/xiaozhi_vn.bin`. Khi cập nhật bo đã cài đúng bảng phân vùng, vùng ứng dụng đang dùng là `0x20000`. Vùng nhạc ngoại tuyến ở `0xA00000` và được giữ khi chỉ cập nhật ứng dụng. Tệp `offline/encode.cjs` dùng để dựng ảnh vùng nhạc khi có các MP3 và danh sách nhạc cục bộ của bản cài.

Repo chứa mã web, dịch vụ đồng bộ, mã firmware sửa đổi, tài nguyên giao diện và cấu hình dựng. Khoá ghép cặp, nhạc, thư viện người dùng, dữ liệu trên flash và các bản firmware đã biên dịch lưu riêng trên máy. Xem thêm [cách dùng trên bo](offline/README.md).
