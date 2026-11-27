# PBL 2

## Chạy giao diện Qt 6 trong VS Code

Tại thư mục dự án, mở terminal PowerShell và chạy:

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\tools\build_ui.ps1
.\PBL2.exe .\data
```

Trong VS Code, Ctrl+Shift+B cũng chạy tác vụ **PBL2: Build Release**.
Script dùng Qt của `qmake6`, trình biên dịch `g++`, CMake và Ninja. Trên máy
phát triển hiện tại, Qt nằm trong `C:\msys64\ucrt64`. CMake và Ninja được
tìm trong PATH, sau đó trong bộ công cụ tạm dùng cho lần build đầu tiên.
Nếu thư mục tạm đã bị dọn, thêm CMake và Ninja vào PATH rồi chạy lại script.

Để thử tạo tài khoản hoặc bán hàng trên bản sao dữ liệu:

```powershell
$demo = Join-Path $env:TEMP ("pbl2-demo-" + [guid]::NewGuid())
Copy-Item -LiteralPath .\data -Destination $demo -Recurse
.\PBL2.exe $demo
```

Ứng dụng mở màn hình thiết lập khi bộ dữ liệu chưa có tài khoản. Sau khi tạo
Admin, đăng nhập lại bằng thông tin vừa đặt. Chức vụ được xác định từ tài khoản.
Các thay đổi nghiệp vụ được lưu khi đăng xuất hoặc đóng cửa sổ chính.

## Các phần giao diện

| Mã nguồn | Chức năng |
|---|---|
| `ui/main.cpp`, `ui/AuthDialog.*` | Khởi động, xử lý lỗi đọc dữ liệu, thiết lập Admin và đăng nhập |
| `ui/MainWindow.*` | Sidebar theo quyền, đổi mật khẩu, đăng xuất và kết thúc phiên |
| `ui/Widgets.*`, `ui/Pages.h` | Bảng, biểu mẫu nhập liệu, bộ lọc, định dạng tiền và thời gian |
| `ui/Reports.cpp` | Tổng quan, doanh thu 7 ngày, thống kê theo kỳ và lịch sử thao tác |
| `ui/Catalog.cpp`, `ui/People.cpp` | Danh mục, sản phẩm, biến thể, tồn kho, khách hàng và nhân viên |
| `ui/Documents.cpp`, `ui/SalesPage.cpp` | Phiếu nhập, POS, hóa đơn và chi tiết chứng từ |
| `ui/resources/fluent.qss`, `ui/resources/resources.qrc` | Giao diện Fluent sáng, tài nguyên tích hợp lúc build |
| `tests/test_main.cpp`, `tests/test_*.cpp` | 18 nhóm test backend độc lập với Qt |

## Tự kiểm thử trên Windows

1. Thử nhập sai xác nhận mật khẩu khi thiết lập Admin, sau đó nhập đúng và đăng nhập.
2. Thêm danh mục, sản phẩm, biến thể và khách hàng. Kiểm tra tìm kiếm, bộ lọc và trạng thái nút khi chọn dòng.
3. Tạo phiếu nhập 4 đơn vị, xác nhận. Bán 2 đơn vị tại POS và kiểm tra tồn còn 2.
4. Kiểm tra hóa đơn, lịch sử, thống kê theo ngày. Đăng xuất rồi mở lại cùng thư mục dữ liệu.
5. Tạo nhân viên, đăng nhập bằng tài khoản đó và kiểm tra sáu trang được phép truy cập.

## Bản Fluent Light và nhập liệu ngay tại chỗ

Nhấp đúp vào `PBL2.exe` ở thư mục gốc để mở ứng dụng. Chương trình đọc `data` cạnh EXE. Đóng ứng dụng trước khi build lại. Để tự chạy test backend trong PowerShell:

```powershell
.\tests\PBL2_Test.exe
```

Chỉ mở một phiên làm việc trên cùng một thư mục TXT để tránh hai phiên lưu đè lên nhau.
Có thể dùng bản sao dữ liệu như hướng dẫn ở trên để thử bản mới song song.

- **Tồn kho → Thêm biến thể**: cạnh ô sản phẩm có nút thêm sản phẩm. Trong form sản phẩm có thể tạo danh mục. Mỗi form chọn lại đối tượng vừa lưu theo ID. Hủy form cha vẫn giữ bản ghi con đã lưu.
- **Nhập hàng → Thêm dòng**: tạo biến thể ngay cạnh danh sách lựa chọn. **Bán hàng → Thêm khách hàng**: tạo và chọn khách trước khi lập hóa đơn.
- **Tổng quan**: biểu đồ cột dùng doanh thu bảy ngày từ ShopManager. Có thể thu gọn sidebar bằng nút dưới tên cửa hàng.
- `ui/Fluent.*` đặt palette sáng, nạp icon và điều khiển hiệu ứng xuất hiện; `ui/RevenueChart.*` vẽ biểu đồ; `ui/EntryForms.*` chứa bốn form nghiệp vụ dùng chung.
- Test dùng dữ liệu mẫu cố định ở `tests/fixtures/data` và tạo thư mục tạm cho mỗi lần chạy.
