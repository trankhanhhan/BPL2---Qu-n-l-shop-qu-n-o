
#include <iostream>
#include "models/import_receipt.h"

using namespace std;

int main() {
    ImportReceipt receipt("PN001", "2026-10-29");

    ImportDetail d1(
        "CTN001", "BT001", 10, 100000
    );

    ImportDetail d2(
        "CTN002", "BT002", 5, 120000
    );

    cout << "Them CTN001: "
         << receipt.addDetail(d1) << '\n';

    cout << "Them CTN002: "
         << receipt.addDetail(d2) << '\n';

    cout << "\n=== CHI TIET PHIEU NHAP ===\n";

    for (const ImportDetail& d : receipt.getDetails()) {
        cout << d.getID() << " | "
             << d.getVariantID() << " | "
             << d.getQuantity() << " | "
             << d.getImportPrice() << " | "
             << d.calculateTotal() << '\n';
    }

    cout << "\nTong tien nhap: "
         << receipt.calculateTotal() << '\n';

    bool completed = receipt.complete();

    cout << "Hoan tat: "
         << (completed ? "Thanh cong" : "That bai")
         << '\n';

    cout << "Them sau hoan tat: "
         << receipt.addDetail(
             ImportDetail("CTN003", "BT003", 2, 90000)
         ) << '\n';

    cout << "Huy phieu: "
         << receipt.cancel() << '\n';

    return 0;
}
