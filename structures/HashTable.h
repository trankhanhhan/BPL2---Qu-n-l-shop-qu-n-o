#pragma once
#include "double_linked_list.h"
#include <string>

struct HashEntry {
    std::string username;
    std::string employeeID;
};

class HashTable {
public:
    static unsigned hashKey(const std::string& username);
    bool insert(const std::string& username, const std::string& employeeID);
    const HashEntry* search(const std::string& username) const;
    bool contains(const std::string& username) const;
    bool remove(const std::string& username);
    void clear();
private:
    static constexpr unsigned bucketCount = 101;
    DoublyLinkedList<HashEntry> buckets[bucketCount];
};
