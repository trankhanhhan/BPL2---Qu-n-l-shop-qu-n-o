
#include <iostream>
#include <cassert>

#include "bll/ImportManager.h"
#include "bll/InvoiceManager.h"

using namespace std;

int main() {
    // ================= KHOI TAO MANAGER =================

    CategoryManager categories;
    ProductManager products(categories);
    VariantManager variants(products);
    ImportManager imports(variants);
    InvoiceManager invoices(variants);

    string categoryID, productID, redID, blueID;
    string importID, invoiceID, detailID, invalidID;

    // ================= TAO DU LIEU =================

    assert(categories.addCategory(
        "Ao thun", categoryID
    ));

    assert(products.addProduct(
        "Ao cotton", categoryID,
        "Brand", "Cotton",
        100000, 150000, productID
    ));

    assert(variants.addVariant(
        productID, "Do", "M", 0, redID
    ));

    assert(variants.addVariant(
        productID, "Xanh", "M", 0, blueID
    ));

    // Ham kiem tra ton kho
    auto checkStock = [&](int red, int blue) {
        assert(
            variants.findByID(redID)
                ->getStockQuantity() == red
        );

        assert(
            variants.findByID(blueID)
                ->getStockQuantity() == blue
        );

        cout << "Ton kho: "
             << red << " | " << blue << '\n';
    };

    checkStock(0, 0);

    // ================= TEST NHAP HANG =================

    assert(imports.createReceipt(
        "2026-11-25", importID
    ));

    assert(imports.addDetail(
        importID, redID, 20, 100000, detailID
    ));

    assert(imports.addDetail(
        importID, blueID, 10, 100000, detailID
    ));

    assert(imports.completeReceipt(importID));

    checkStock(20, 10);

    // ================= TEST TAO HOA DON =================

    assert(invoices.createInvoice(
        "2026-11-25", "", "NV001", invoiceID
    ));

    assert(invoices.addDetail(
        invoiceID, redID, 3, 150000, detailID
    ));

    assert(invoices.addDetail(
        invoiceID, blueID, 2, 150000, detailID
    ));

    // Hoa don Draft chua tru kho
    checkStock(20, 10);

    // ================= TEST TONG TIEN =================

    const InvoiceReceipt* invoice =
        invoices.findByID(invoiceID);

    assert(invoice != nullptr);
    assert(invoice->calculateTotal() == 750000);

    // Duyet danh sach lien ket kep
    invoice->getDetails().forEach(
        [](const InvoiceDetail& d) {
            cout << d.getID() << " | "
                 << d.getVariantID() << " | "
                 << d.getQuantity() << " | "
                 << d.calculateTotal() << '\n';
        }
    );

    // ================= TEST BAN HANG =================

    assert(invoices.completeInvoice(invoiceID));

    checkStock(17, 8);

    // Khong cho hoan tat lan hai
    assert(!invoices.completeInvoice(invoiceID));

    // ================= TEST HUY HOA DON =================

    assert(invoices.cancelInvoice(invoiceID));

    checkStock(20, 10);

    // Khong cho huy lan hai
    assert(!invoices.cancelInvoice(invoiceID));

   
    // ================= TEST THIEU TON KHO =================

    cerr << "[1] Tao hoa don thu hai" << endl;

    assert(invoices.createInvoice(
        "2026-11-25", "", "NV001", invalidID
    ));

    cerr << "[2] Them chi tiet ao do" << endl;

    assert(invoices.addDetail(
        invalidID, redID, 1, 150000, detailID
    ));

    cerr << "[3] Them chi tiet ao xanh" << endl;

    assert(invoices.addDetail(
        invalidID, blueID, 11, 150000, detailID
    ));

    cerr << "[4] Hoan tat hoa don" << endl;

    assert(!invoices.completeInvoice(invalidID));

    cerr << "[5] Kiem tra ton kho" << endl;

    checkStock(20, 10);

    cout << "ALL TESTS PASSED\n";

    return 0;
}

