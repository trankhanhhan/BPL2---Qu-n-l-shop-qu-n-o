#include "test_support.h"
#include "../structures/HashTable.h"

void test_hash_table() {
    HashTable table;
    CHECK(HashTable::hashKey("Aa")==HashTable::hashKey("BB"));
    CHECK(table.insert("Aa","NV1") && table.insert("BB","NV2"));
    CHECK(!table.insert("Aa","NV3") && table.search("Aa")->employeeID=="NV1");
    CHECK(table.remove("Aa") && !table.remove("Aa") && table.contains("BB"));
    table.clear();
    CHECK(!table.search("BB"));
}
