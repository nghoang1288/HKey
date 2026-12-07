# Nhật ký quyết định của HKey

Quyết định riêng của HKey, mới nhất ở trên. Mã `H-xx` dùng để gắn tag cho test case,
giống mã `D-xx` của Vikey ([docs/upstream/VIKEY_DECISIONS.md](docs/upstream/VIKEY_DECISIONS.md)).

Trạng thái: **Shipped**, **Agreed**, **Rejected**.

## H8. Đồng bộ KeyStates khi Backspace và reset phiên gõ nhất quán
**Trạng thái:** Shipped 1.2.3
**Vấn đề:** khi ngắt từ bằng phím không phải ký tự hoặc đổi ngữ cảnh, `_typingStates` / `_spaceCount` không được dọn đồng bộ; bấm Backspace sau đó có thể kéo lại từ phiên trước gây lỗi chính tả và mất dấu dù đang ở chế độ `V`. Ngoài ra, bấm Backspace trong từ có dấu không gỡ phím tạo dấu tương ứng khỏi `KeyStates`, và khi tắt kiểm tra chính tả (`vCheckSpelling = 0`) thì `tempDisableKey` không được reset.
**Quyết định:**
- Thêm `resetTypingSession()` xóa sạch `_typingStates`, `_specialChar`, `_spaceCount = 0` và `vAutoSwitchForget()`, gọi tại các điểm chuyển ngữ cảnh/phiên trong `Core.cpp`.
- Đồng bộ `KeyStates` bằng `removeLastKeyState()` khi Backspace xóa ký tự có dấu/thanh (giữ `TONEW_MASK` nếu từ vẫn còn `ư`/`ơ`) và reset `tempDisableKey = false` khi `vCheckSpelling == 0`.
**Test:** `Tools/autoswitch/rules/rules.tsv` (mã `H8`) và `Windows/Tests/unit_test.cpp` (Test 10).

## H7. Updater kiểm chữ ký Ed25519
**Trạng thái:** Agreed (dự kiến 1.3.0)
**Vấn đề:** updater 1.0.26–1.2.x chỉ so SHA-256 với `SHA256SUMS.txt` nằm cùng release, nên không chống được trường hợp release bị thay.
**Quyết định:** manifest `update.txt` ký Ed25519, khóa giữ ngoài repo; updater nhúng public key, từ chối mọi bản không có chữ ký hợp lệ hoặc có version ≤ version hiện tại. Phiên bản 1.3.0 vẫn kèm asset cũ để máy đang chạy 1.2.x cập nhật được.

## H6. Auto-correct (TouchModel) trên bàn phím vật lý
**Trạng thái:** Shipped 1.2.2
**Quyết định:** bật mặc định (`AutoCorrect = 1`, có công tắc tắt trong Settings) và hỗ trợ hoàn tác bằng Backspace ngay sau khi tự sửa (`UndoAutoFixWithBackspace` + `_autoCorrectUndoneRaw` chặn sửa lặp lại cùng một từ thô).
**Lưu ý:** TouchModel của Vikey được tinh chỉnh cho bàn phím cảm ứng iOS; ngưỡng false-fix trên desktop cần theo dõi và đo lại nếu mở rộng tập từ.

## H5. Chế độ trễ phím cho Terminal/Electron; tự viết hoa
**Trạng thái:** Shipped 1.0.26
**Quyết định:**
- Bật mặc định chế độ trễ phím (`TerminalDelayEnabled = 1`, mặc định `15 ms` qua `SendInput` + `timeBeginPeriod(1)`) cho nhóm ứng dụng Terminal/CLI và Electron/Chromium để tránh mất thứ tự Backspace và ký tự Unicode khi thay từ nhanh.
- Bật mặc định tự viết hoa đầu câu (`AutoCapitalize = 1` qua `AutoCap.h`), tôn trọng số thập phân, URL, từ viết tắt và hủy nếu bấm Backspace hoàn tác.

## H4. Bỏ autostart bằng Task Scheduler (quyền admin)
**Trạng thái:** Shipped 1.0.26
**Lý do:** tạo Scheduled Task chạy với quyền cao bị Windows Defender gắn cờ nhầm. Autostart hiện dùng khóa registry người dùng `HKCU\Software\Microsoft\Windows\CurrentVersion\Run` (`HKey`), đồng thời tự dọn legacy task cũ nếu tồn tại.

## H3. Không hiện onboarding ở lần chạy đầu
**Trạng thái:** Shipped 1.0.26
**Lý do:** trên Windows, người dùng bản portable hoặc bộ cài kỳ vọng mở `HKey.exe` là gõ được ngay ở khay hệ thống thay vì bị chặn bởi hộp thoại hướng dẫn 4 bước; bảng hướng dẫn vẫn mở được từ Settings khi cần.

## H2. Cập nhật qua GitHub Releases, bản portable
**Trạng thái:** Shipped 1.0.25
**Quyết định:** bỏ appcast `vikey.app`; kiểm tra bản mới qua GitHub Releases (`nghoang1288/HKey`); phát hành song song bộ cài Inno Setup (per-user, không cần admin) và bản portable chạy trực tiếp `HKey.exe`.

## H1. Gõ tắt (macro.txt)
**Trạng thái:** Shipped 1.0.25
**Bối cảnh:** Vikey đã bỏ gõ tắt (`VIKEY_DECISIONS` mục 10). Người dùng UniKey/EVKey cần tính năng này.
**Quyết định:**
- Đọc `k:không` và `k||không` (tương thích UniKey/EVKey) trong `macro.txt` cạnh `HKey.exe` hoặc `LocalAppData\HKey`.
- Khớp chữ hoa/thường: `k` -> `không`, `K` -> `Không`, `K` (Caps Lock) -> `KHÔNG`.
- Thay chữ bằng một lần `SendInput` (không nháy phím, không kẹt autocomplete).
- Tự nạp lại khi file được lưu (`ReadDirectoryChangesW` / timestamp check).
**Test:** `Windows/Tests/macro_test.cpp`.
