
#include <iostream>
#include <vector>
#include "models/Category.h"

using namespace std;

void showCategories(const vector<Category>& categories) {
    cout << "\n=== DANH SACH DANH MUC ===\n";

    for (const Category& c : categories) {
        cout << c.getID() << " - "
             << c.getName() << " - "
             << (c.getStatus() ? "Hoat dong" : "Da xoa")
             << endl;
    }
}

int main() {
    vector<Category> categories;

    // 1. Them danh muc
    categories.emplace_back("DM001", "Ao");
    categories.emplace_back("DM002", "Quan");
    categories.emplace_back("DM003", "Vay");

    showCategories(categories);

    // 2. Sua danh muc
    categories[0].setName("Ao thun");

    // 3. Xoa mem danh muc
    categories[1].softDelete();

    showCategories(categories);

    // 4. Khoi phuc danh muc
    categories[1].restore();

    showCategories(categories);

    return 0;
}
