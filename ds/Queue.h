// QUEUE made with a linked list (supporting structure)
// First in, first out: add at the rear, remove from the front.
#ifndef QUEUE_H
#define QUEUE_H
#include <stdio.h>

// Used for the recent activity list.
// T is the type of record kept in the queue.
template <class T>
class Queue {
public:
    struct node {
        T info;          // the record
        node* link;      // the next node
    };

    Queue() {
        front = NULL;
        rear = NULL;
        count = 0;
    }

    ~Queue() {
        clear();
    }

    // Add at the rear.
    void insert(const T& data) {
        node* tmp = new node;
        tmp->info = data;
        tmp->link = NULL;

        if (front == NULL) {
            front = tmp;
        } else {
            rear->link = tmp;
        }
        rear = tmp;
        count++;
    }

    // Remove from the front.
    void del() {
        if (front == NULL) {
            return;                  // queue is empty
        }
        node* tmp = front;
        front = front->link;
        delete tmp;
        count--;
    }

    void clear() {
        while (front != NULL) {
            del();
        }
    }

    node* getFront() const {
        return front;
    }

    int size() const {
        return count;
    }

    bool isEmpty() const {
        return count == 0;
    }

private:
    node* front;
    node* rear;
    int count;
};

#endif
