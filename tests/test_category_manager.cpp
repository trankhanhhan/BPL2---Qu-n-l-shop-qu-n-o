#include "test_support.h"

void test_category_manager() {
    CategoryManager manager;
    string id;
    CHECK(!manager.addCategory(" ",id));
    CHECK(manager.addExisting(Category("DM010","Ao")));
    CHECK(!manager.addExisting(Category("DM010","Quan")));
    CHECK(manager.addCategory("Quan",id) && id=="DM011");
    CHECK(manager.deleteCategory(id) && manager.restoreCategory(id));
}
