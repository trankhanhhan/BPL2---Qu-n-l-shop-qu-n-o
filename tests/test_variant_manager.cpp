#include "test_support.h"

void test_variant_manager() {
    auto data=readFixture();
    string id;
    CHECK(!data->variants.addVariant("SP999","Do","M",1,id));
    CHECK(data->variants.addVariant("SP001","Tim","XL",2,id));
    CHECK(!data->variants.addVariant("SP001","Tim","XL",2,id));
    CHECK(!data->variants.decreaseStock(id,3) && data->variants.decreaseStock(id,2));
    CHECK(data->variants.findByID(id)->getStockQuantity()==0);
}
