#include "test_support.h"

void test_product_manager() {
    auto data=readFixture();
    string id;
    CHECK(!data->products.addProduct("Ao","DM999","","",10,20,id));
    CHECK(data->products.addProduct("Test","DM001","","",10,20,id));
    CHECK(!data->products.addExisting(*data->products.findByID(id)));
    CHECK(data->products.deleteProduct(id) && !data->products.isProductAvailable(id));
}
