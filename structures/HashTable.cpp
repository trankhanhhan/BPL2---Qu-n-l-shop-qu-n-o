#include "HashTable.h"

unsigned HashTable::hashKey(const std::string& username) {
    unsigned index = 0;
    for (unsigned char c : username) index = (index * 31 + c) % bucketCount;
    return index;
}
const HashEntry* HashTable::search(const std::string& username) const {
    return buckets[hashKey(username)].findIf([&](const HashEntry& entry) {
        return entry.username == username;
    });
}
bool HashTable::contains(const std::string& username) const { return search(username) != nullptr; }
bool HashTable::insert(const std::string& username, const std::string& employeeID) {
    if (username.empty() || employeeID.empty() || contains(username)) return false;
    buckets[hashKey(username)].pushBack({username, employeeID});
    return true;
}
bool HashTable::remove(const std::string& username) {
    return buckets[hashKey(username)].removeIf([&](const HashEntry& entry) {
        return entry.username == username;
    });
}
void HashTable::clear() {
    for (auto& bucket : buckets) bucket.clear();
}
