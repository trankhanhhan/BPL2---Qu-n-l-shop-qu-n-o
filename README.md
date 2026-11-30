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
Mỗi thao tác lưu ngay các file liên quan khi thành công. Đăng xuất hủy phiên
và giải phóng dữ liệu đã đọc.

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

### Kiểm thử phân quyền riêng

```powershell
cmake --build .\build-release --target test_security
.\build-release\test_security.exe
```

Test tạo bản sao fixture trong thư mục tạm. Nó kiểm tra luồng đăng nhập,
phân quyền, phạm vi hóa đơn, giá nhập, lưu chọn lọc, tồn kho và lịch sử.

### Giới hạn của dữ liệu TXT

Ứng dụng kiểm tra quyền trước khi đọc dữ liệu theo chức năng. Employee chỉ
nhận hóa đơn của mình và chỉ thấy giá bán trong danh sách sản phẩm.
Bản TXT cũ lưu dấu thiết lập Admin trong dòng chú thích đầu file lịch sử.
Khi file tài khoản chưa có mật khẩu, ứng dụng kiểm tra dấu này để phát hiện
trường hợp dữ liệu tài khoản đã bị mất.

TXT không có chỉ mục nên bộ đọc phải duyệt
qua các dòng để tìm bản ghi thuộc tài khoản. Khi xác nhận bán hàng, hệ thống
đọc mã biến thể và trạng thái phiếu nhập để khóa các phiếu liên quan.

Quyền trong ứng dụng chỉ áp dụng qua giao diện và API nghiệp vụ. Người có
quyền đọc hoặc sửa thư mục TXT bằng Windows có thể xem, sao chép hoặc thay đổi
dữ liệu. Quyền truy cập thư mục cần được giới hạn bằng tài khoản hệ điều hành.

Ứng dụng khóa thư mục trong lúc đọc hoặc lưu, chuẩn bị file mới và giữ bản
sao để khôi phục khi thao tác ghi thất bại. Nếu máy mất điện hoặc tiến trình
bị dừng giữa lúc thay nhiều file, có thể phải khôi phục từ bản sao trong
`.filehandler-tmp/backup` và xử lý khóa `.shop-lock` còn sót.

- **Tồn kho → Thêm biến thể**: cạnh ô sản phẩm có nút thêm sản phẩm. Trong form sản phẩm có thể tạo danh mục. Mỗi form chọn lại đối tượng vừa lưu theo ID. Hủy form cha vẫn giữ bản ghi con đã lưu.
- **Nhập hàng → Thêm dòng**: tạo biến thể ngay cạnh danh sách lựa chọn. **Bán hàng → Thêm khách hàng**: tạo và chọn khách trước khi lập hóa đơn.
- **Tổng quan**: biểu đồ cột dùng doanh thu bảy ngày từ ShopManager. Có thể thu gọn sidebar bằng nút dưới tên cửa hàng.
- `ui/Fluent.*` đặt palette sáng, nạp icon và điều khiển hiệu ứng xuất hiện; `ui/RevenueChart.*` vẽ biểu đồ; `ui/EntryForms.*` chứa bốn form nghiệp vụ dùng chung.
- Test dùng dữ liệu mẫu cố định ở `tests/fixtures/data` và tạo thư mục tạm cho mỗi lần chạy.
