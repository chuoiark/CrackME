# CrackMe - Dynamic Cipher Lab (C++ Win32)

Ứng dụng CrackMe / Reverse-Engineering mini-game viết bằng C++ (Win32 API) với bộ sinh mật khẩu & khóa mã hóa ngẫu nhiên theo từng lượt chơi.

## Tính năng chính

- **Màn hình khóa khởi động**: Khung nhập mật khẩu đơn giản kèm lựa chọn 5 cấp độ khó trước khi vào mini-game.
- **Giao diện chia 2 khung**:
  - **Khung trái (Nhân & Bộ nhớ App)**: 4 tab (`1. Nhân / Code`, `2. RAM & Hex`, `3. ASM / VM`, `4. Nhật ký`) cho phép soi mã nguồn/bytecode, bộ nhớ `AuthFrame` thời gian thực và trace thực thi.
  - **Khung phải (Nhập mật khẩu & Công cụ dò)**: Ô nhập pass, công cụ giải mã nhanh (`Hex -> XOR -> ASCII` và `SwapNib`), gợi ý theo cấp và nút tạo key mới.
- **5 cấp độ khó tăng dần**:
  1. **Dễ**: Key ngẫu nhiên lưu trực tiếp kèm các lỗi kinh điển (`strcpy` buffer overflow, backdoor, `strncmp`).
  2. **Trung bình**: Mã hóa XOR ngẫu nhiên mỗi lượt + rò rỉ side-channel + `debug_flag` override.
  3. **Khó**: Code macro obfuscated dùng phép biến đổi `XOR + i*k2 + ROTL` + lỗ hổng ghi đè `magic_token` 4 byte trên stack frame.
  4. **Rất khó**: Mã nguồn bị khóa, chạy trên **CipherVM v2** bytecode (`ADD`, `XOR`, `SWAP_NIB`, `STEP_XOR`) + yêu cầu vượt 2 guard trên stack.
  5. **Ác mộng**: Core stripped, chuỗi mã hóa **CBC-XOR + SwapNibbles + RoundKey[4]** kèm cơ chế **Anti-Bruteforce** tự xoay lại toàn bộ key sau 12 lần thử sai.
- **Pass khẩn cấp**: Nhập `Banana` ở màn hình khóa hoặc trong mini-game để thoát ứng dụng ngay lập tức.

## Tự biên dịch (MinGW-w64 g++)

```bat
build.bat
```

Hoặc chạy trực tiếp file [BananaCrackMe.exe](BananaCrackMe.exe).
