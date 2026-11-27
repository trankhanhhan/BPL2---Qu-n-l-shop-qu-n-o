#include "test_support.h"

void test_linked_list() {
    DoublyLinkedList<int> values;
    CHECK(values.empty());
    values.pushBack(2);
    values.pushFront(1);
    auto copy=values;
    CHECK(copy.removeIf([](int n){return n==2;}));
    DoublyLinkedList<int> end;
    end.pushBack(3);
    values.append(std::move(end));
    int reverse=0;
    values.forEachReverse([&](int n){reverse=10*reverse+n;});
    CHECK(reverse==321 && end.empty() && copy.size()==1);
    values=std::move(copy);
    CHECK(copy.empty() && values.size()==1);
    values.clear();
    CHECK(!values.removeIf([](int){return true;}));
}
