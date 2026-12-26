// DOUBLY LINKED LIST (supporting structure)
// Each node holds one record, the previous node and the next node.
// We use new and delete (not malloc and free) because records hold std::string.
#ifndef DOUBLYLINKEDLIST_H
#define DOUBLYLINKEDLIST_H
#include <stdio.h>

// Used for the lines of the cart and for the list of changes (Undo).
// T is the type of record kept in the list.
template <class T>
class DoublyLinkedList {
public:
    DoublyLinkedList() {
        start = NULL;
        count = 0;
    }

    ~DoublyLinkedList() {
        clear();
    }

    void addatend(const T& data) {
        insertAt(count, data);
    }

    // The new node will be at this position.
    void insertAt(int position, const T& data) {
        if (position < 0 || position > count) {
            return;
        }

        node* tmp = new node;
        tmp->info = data;
        tmp->prev = NULL;
        tmp->next = NULL;

        if (position == 0) {                    // new first node
            tmp->next = start;
            if (start != NULL) {
                start->prev = tmp;
            }
            start = tmp;
        } else {                                // put it after node q
            node* q = nodeAt(position - 1);
            tmp->prev = q;
            tmp->next = q->next;
            if (q->next != NULL) {
                q->next->prev = tmp;
            }
            q->next = tmp;
        }
        count++;
    }

    // Delete the node at this position and give back its record.
    T removeAt(int position) {
        node* tmp = nodeAt(position);

        if (tmp->prev == NULL) {                // it is the first node
            start = tmp->next;
        } else {
            tmp->prev->next = tmp->next;
        }
        if (tmp->next != NULL) {
            tmp->next->prev = tmp->prev;
        }

        T data = tmp->info;
        delete tmp;
        count--;
        return data;
    }

    // The record at this position (0 to size() - 1). It can be changed.
    T& at(int position) {
        return nodeAt(position)->info;
    }

    // The same, for a list that must not be changed.
    const T& at(int position) const {
        return nodeAt(position)->info;
    }

    void clear() {
        while (start != NULL) {
            removeAt(0);
        }
    }

    int size() const {
        return count;
    }

    bool isEmpty() const {
        return count == 0;
    }

private:
    struct node {
        T info;          // the record
        node* prev;      // the previous node
        node* next;      // the next node
    };

    node* start;
    int count;

    node* nodeAt(int position) const {
        node* q = start;
        for (int i = 0; i < position; i++) {
            q = q->next;
        }
        return q;
    }
};

#endif
