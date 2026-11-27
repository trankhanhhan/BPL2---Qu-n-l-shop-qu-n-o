
#ifndef DOUBLY_LINKED_LIST_H
#define DOUBLY_LINKED_LIST_H

#include <cstddef>
#include <utility>

template <typename T>
class DoublyLinkedList {
    private:
        struct Node {
            T data;
            Node* prev;
            Node* next;
            explicit Node(const T& value)
                : data(value), prev(nullptr), next(nullptr) {}
        };
        Node* head;
        Node* tail;
        std::size_t count;

    public:
        // Constructor 
        DoublyLinkedList()
            : head(nullptr), tail(nullptr), count(0) {}

        // Copy Constructor 
        DoublyLinkedList(const DoublyLinkedList& other)
            : DoublyLinkedList() {
            try {
                other.forEach([this](const T& data) {
                    pushBack(data);
                });
            } catch (...) {
                clear();
                throw;
            }
        }
        // Copy Assignment
        DoublyLinkedList& operator=(
            const DoublyLinkedList& other) {
            if (this != &other) {
                DoublyLinkedList temp(other);
                std::swap(head, temp.head);
                std::swap(tail, temp.tail);
                std::swap(count, temp.count);
            }
            return *this;
        }

        // Move Constructor 
        DoublyLinkedList(DoublyLinkedList&& other) noexcept
            : head(other.head),
            tail(other.tail),
            count(other.count) {
            other.head = nullptr;
            other.tail = nullptr;
            other.count = 0;
        }

        // Move Assignment 
        DoublyLinkedList& operator=(
            DoublyLinkedList&& other) noexcept {
            if (this != &other) {
                clear();
                head = other.head;
                tail = other.tail;
                count = other.count;
                other.head = nullptr;
                other.tail = nullptr;
                other.count = 0;
            }
            return *this;
        }

        // Destructor 
        ~DoublyLinkedList() {
            clear();
        }

        // Them vao cuoi 
        void pushBack(const T& value) {
            Node* newNode = new Node(value);
            if (tail == nullptr) {
                head = tail = newNode;
            } else {
                newNode->prev = tail;
                tail->next = newNode;
                tail = newNode;
            }
            ++count;
        }

        // Them vao dau 
        void pushFront(const T& value) {
            Node* newNode = new Node(value);
            if (head == nullptr) {
                head = tail = newNode;
            } else {
                newNode->next = head;
                head->prev = newNode;
                head = newNode;
            }
            ++count;
        }

        //Tim kiem va cho phep sua du lieu
        template <typename Predicate>
        T* findIf(Predicate condition) {
            Node* current = head;
            while (current != nullptr) {
                if (condition(current->data)) {
                    return &current->data;
                }
                current = current->next;
            }
            return nullptr;
        }

        // Tim kiem chi doc
        template <typename Predicate>
        const T* findIf(Predicate condition) const {
            // [SUA 4] Dung const Node* cho ham const
            const Node* current = head;
            while (current != nullptr) {
                if (condition(current->data)) {
                    return &current->data;
                }
                current = current->next;
            }
            return nullptr;
        }

        //Duyet va cho phep cap nhat du lieu
        template <typename Func>
        void forEach(Func func) {
            Node* current = head;
            while (current != nullptr) {
                func(current->data);
                current = current->next;
            }
        }

        // Duyet tu dau den cuoi - chi doc
        template <typename Func>
        void forEach(Func func) const {
            // [SUA 5] Dung const Node*
            const Node* current = head;
            while (current != nullptr) {
                func(current->data);
                current = current->next;
            }
        }

        // Duyet tu cuoi ve dau 
        template <typename Func>
        void forEachReverse(Func func) const {
            const Node* current = tail;
            while (current != nullptr) {
                func(current->data);
                current = current->prev;
            }
        }

        // Noi cac node da cap phat, khong the loi giua giao dich.
        void append(DoublyLinkedList&& other) noexcept {
            if (this == &other || !other.head) return;
            if (tail) tail->next = other.head;
            else head = other.head;
            other.head->prev = tail;
            tail = other.tail;
            count += other.count;
            other.head = other.tail = nullptr;
            other.count = 0;
        }

        // Lay so luong
        std::size_t size() const {
            return count;
        }

        // Kiem tra rong
        bool empty() const {
            return count == 0;
        }

        // Xoa toan bo danh sach 
        void clear() {
            Node* current = head;
            while (current != nullptr) {
                Node* nextNode = current->next;
                delete current;
                current = nextNode;
            }
            head = nullptr;
            tail = nullptr;
            count = 0;
        }

        // Xoa phan tu theo dieu kien 
        template <typename Predicate>
        bool removeIf(Predicate condition) {
            Node* current = head;
            while (current != nullptr) {
                if (condition(current->data)) {
                    if (current->prev != nullptr) {
                        current->prev->next = current->next;
                    } else {
                        head = current->next;
                    }
                    if (current->next != nullptr) {
                        current->next->prev = current->prev;
                    } else {
                        tail = current->prev;
                    }
                    delete current;
                    --count;
                    return true;
                }
                current = current->next;
            }
            return false;
        }
};

#endif
