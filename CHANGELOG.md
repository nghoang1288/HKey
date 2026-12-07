# Changelog

Định dạng theo [Keep a Changelog](https://keepachangelog.com/vi/1.1.0/).
Mỗi bản phát hành **phải** có mục ở đây; CI lấy nội dung mục này làm release notes.

## [Unreleased]

## [1.2.3] - 2026-12-03
### Sửa
- Mất chữ tiếng Việt sau khi Backspace; đồng bộ lại `KeyStates` khi xóa ký tự có dấu.
- Reset đầy đủ trạng thái gõ (`resetTypingSession()`) khi đổi ứng dụng, trang web hoặc ngôn ngữ.
- Reset `tempDisableKey` khi Backspace trong chế độ tắt kiểm tra chính tả.

## [1.2.2] - 2026-11-27
### Thêm
- Tự sửa lỗi gõ (`TouchModel`), hoàn tác bằng Backspace và nút bật/tắt trong Settings.

## [1.2.1] - 2026-11-26
### Thay đổi
- Gia cố và tối ưu engine/app.
### Sửa
- Lỗi focus menu bar trên Chrome khi bấm `Alt+Z`.
- `Uint64` dùng `uint64_t` thay cho `unsigned long` (tránh sai kích thước 32-bit trên Windows).

## [1.0.28] - 2026-11-17
### Sửa
- Cấu hình CMake cho static MSVC runtime (`/MT`) đặt đúng sau `project()`.

## [1.0.27] - 2026-11-17
### Thay đổi
- Liên kết tĩnh MSVC runtime: file exe chạy trực tiếp không cần cài VC++ Redistributable.

## [1.0.26] - 2026-11-17
### Thêm
- Updater cho bản portable (kiểm tra SHA-256); CI tự động đóng gói phát hành.
- Chế độ trễ phím cho Terminal/Electron; tự viết hoa đầu câu (`AutoCap`).
### Thay đổi
- Bỏ autostart qua Task Scheduler (bị Windows Defender gắn cờ).
- Không hiện onboarding ở lần chạy đầu.

## [1.0.25] - 2026-11-01
### Thêm
- Phiên bản đầu tiên: đổi tên sang HKey, gõ tắt (`macro.txt`), tự cập nhật từ GitHub Releases.
### Thay đổi
- Giao diện gọn hơn (bỏ nút góp ý).
