#include "test_support.h"
#include "../bll/IDGenerator.h"

void test_id_generator() {
    CHECK(IDGenerator::generate("HD",1)=="HD001");
    CHECK(IDGenerator::generate("HD",1000)=="HD1000");
    CHECK(IDGenerator::generate("PN",0).empty() && IDGenerator::generate("PN",-1).empty());
}
