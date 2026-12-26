// SINGLY LINKED LIST (supporting structure)
// Each node holds one record and the address of the next node.
// We use new and delete (not malloc and free) because records hold std::string.
#ifndef SINGLYLINKEDLIST_H
#define SINGLYLINKEDLIST_H
#include <stdio.h>

// Used for order history, items of an order, recipes and orders being cooked.
// T is the type of record kept in the list.
template <class T>
class SinglyLinkedList {
public:
    struct node {
        T info;          // the record
        node* link;      // the next node
    };

    SinglyLinkedList() {
        start = NULL;
        count = 0;
    }

    ~SinglyLinkedList() {
        clear();
    }

    // Used when a list is copied into a new list.
    SinglyLinkedList(const SinglyLinkedList& other) {
        start = NULL;
        count = 0;
        copy(other);
    }

    // Used when one list is assigned to another: list1 = list2;
    SinglyLinkedList& operator=(const SinglyLinkedList& other) {
        if (this != &other) {
            clear();
            copy(other);
        }
        return *this;
    }

    // Add at the beginning.
    void addatbeg(const T& data) {
        node* tmp = new node;
        tmp->info = data;
        tmp->link = start;
        start = tmp;
        count++;
    }

    // Add at the end.
    void addatend(const T& data) {
        node* tmp = new node;
        tmp->info = data;
        tmp->link = NULL;

        if (start == NULL) {
            start = tmp;
        } else {
            node* q = start;
            while (q->link != NULL) {
                q = q->link;
            }
            q->link = tmp;
        }
        count++;
    }

    // Delete the node at this position. The first position is 0.
    void removeAt(int position) {
        if (position < 0 || position >= count) {
            return;
        }

        node* tmp;
        if (position == 0) {
            tmp = start;
            start = start->link;
        } else {
            node* q = start;                 // q stops just before the node
            for (int i = 0; i < position - 1; i++) {
                q = q->link;
            }
            tmp = q->link;
            q->link = tmp->link;
        }
        delete tmp;
        count--;
    }

    void clear() {
        while (start != NULL) {
            removeAt(0);
        }
    }

    node* getStart() const {
        return start;
    }

    int size() const {
        return count;
    }

    bool isEmpty() const {
        return count == 0;
    }

private:
    node* start;
    int count;

    void copy(const SinglyLinkedList& other) {
        node* ptr = other.start;
        while (ptr != NULL) {
            addatend(ptr->info);
            ptr = ptr->link;
        }
    }
};

#endif
