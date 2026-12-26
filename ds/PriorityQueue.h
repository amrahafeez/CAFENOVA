// PRIORITY QUEUE made with a linked list (supporting structure)
// The list is kept in priority order: the smaller number is served first.
// Equal priorities are served first come, first served.
#ifndef PRIORITYQUEUE_H
#define PRIORITYQUEUE_H
#include <stdio.h>

// Used for the kitchen: 1 = priority order, 2 = normal order.
class PriorityQueue {
public:
    struct node {
        int info;            // the order ID
        int priority;
        node* link;          // the next node
    };

    PriorityQueue() {
        front = NULL;
        count = 0;
    }

    ~PriorityQueue() {
        clear();
    }

    void insert(int item, int priority) {
        node* tmp = new node;
        tmp->info = item;
        tmp->priority = priority;
        tmp->link = NULL;

        if (front == NULL || priority < front->priority) {
            tmp->link = front;       // new first node
            front = tmp;
        } else {
            node* q = front;         // find the place for the new node
            while (q->link != NULL && q->link->priority <= priority) {
                q = q->link;
            }
            tmp->link = q->link;
            q->link = tmp;
        }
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
    int count;
};

#endif
