// AVL TREE: the main data structure of CAFENOVA.
// It is a binary search tree that stays balanced: at every node the heights
// of the left and right side differ by at most 1. So search is always fast.
#ifndef AVLTREE_H
#define AVLTREE_H
#include <stdio.h>
#include <vector>      // only used to hand a list of records to the screens

// Used for menu items, customers, ingredients, orders and phone numbers.
// K is the type of the key, V is the type of the record stored with it.
template <class K, class V>
class AVLTree {
public:
    struct node {
        K key;           // used to compare
        V info;          // the record
        int height;      // height of this node (a leaf has height 1)
        node* lchild;    // left child
        node* rchild;    // right child
    };

    AVLTree() {
        root = NULL;
        count = 0;
        comparisons = 0;
    }

    ~AVLTree() {
        clear();
    }

    // Returns false if the key is already in the tree.
    bool insert(const K& key, const V& info) {
        if (find(key) != NULL) {
            return false;
        }
        root = insertNode(root, key, info);
        count++;
        return true;
    }

    // Returns false if the key is not in the tree.
    bool del(const K& key) {
        if (find(key) == NULL) {
            return false;
        }
        root = delNode(root, key);
        count--;
        return true;
    }

    // Gives the address of the record, or NULL if the key is not there.
    V* find(const K& key) const {
        node* ptr = root;
        comparisons = 0;
        while (ptr != NULL) {
            comparisons++;
            if (key < ptr->key) {
                ptr = ptr->lchild;
            } else if (key > ptr->key) {
                ptr = ptr->rchild;
            } else {
                return &ptr->info;
            }
        }
        return NULL;
    }

    // Puts the address of every record in the list, smallest key first.
    void inorder(std::vector<V*>& list) const {
        inorderFrom(root, list);
    }

    void clear() {
        freeNodes(root);
        root = NULL;
        count = 0;
    }

    int size() const {
        return count;
    }

    bool isEmpty() const {
        return count == 0;
    }

    int height() const {
        return heightOf(root);
    }

    node* getRoot() const {            // used by the tests
        return root;
    }

    int lastComparisons() const {      // used by the tests
        return comparisons;
    }

private:
    node* root;
    int count;
    mutable int comparisons;     // "mutable" lets find() change it

    int heightOf(node* ptr) const {
        if (ptr == NULL) {
            return 0;
        }
        return ptr->height;
    }

    // Height = the taller child + 1.
    void setHeight(node* ptr) {
        int left = heightOf(ptr->lchild);
        int right = heightOf(ptr->rchild);
        if (left > right) {
            ptr->height = left + 1;
        } else {
            ptr->height = right + 1;
        }
    }

    // Right rotation: the left child moves up.
    node* rotateRight(node* ptr) {
        node* tmp = ptr->lchild;
        ptr->lchild = tmp->rchild;
        tmp->rchild = ptr;
        setHeight(ptr);
        setHeight(tmp);
        return tmp;
    }

    // Left rotation: the right child moves up.
    node* rotateLeft(node* ptr) {
        node* tmp = ptr->rchild;
        ptr->rchild = tmp->lchild;
        tmp->lchild = ptr;
        setHeight(ptr);
        setHeight(tmp);
        return tmp;
    }

    // Makes one node balanced again. There are four cases.
    node* balance(node* ptr) {
        setHeight(ptr);
        int difference = heightOf(ptr->lchild) - heightOf(ptr->rchild);

        if (difference > 1) {                                   // left side too tall
            node* child = ptr->lchild;
            if (heightOf(child->lchild) < heightOf(child->rchild)) {
                ptr->lchild = rotateLeft(child);                // Left Right case
            }
            return rotateRight(ptr);                            // Left Left case
        }

        if (difference < -1) {                                  // right side too tall
            node* child = ptr->rchild;
            if (heightOf(child->rchild) < heightOf(child->lchild)) {
                ptr->rchild = rotateRight(child);               // Right Left case
            }
            return rotateLeft(ptr);                             // Right Right case
        }

        return ptr;                                             // already balanced
    }

    node* insertNode(node* ptr, const K& key, const V& info) {
        if (ptr == NULL) {                       // empty place found
            node* tmp = new node;
            tmp->key = key;
            tmp->info = info;
            tmp->height = 1;
            tmp->lchild = NULL;
            tmp->rchild = NULL;
            return tmp;
        }
        if (key < ptr->key) {
            ptr->lchild = insertNode(ptr->lchild, key, info);
        } else {
            ptr->rchild = insertNode(ptr->rchild, key, info);
        }
        return balance(ptr);
    }

    node* delNode(node* ptr, const K& key) {
        if (ptr == NULL) {
            return NULL;
        }

        if (key < ptr->key) {
            ptr->lchild = delNode(ptr->lchild, key);
        } else if (key > ptr->key) {
            ptr->rchild = delNode(ptr->rchild, key);
        } else if (ptr->lchild == NULL) {        // no left child
            node* child = ptr->rchild;
            delete ptr;
            return child;
        } else if (ptr->rchild == NULL) {        // no right child
            node* child = ptr->lchild;
            delete ptr;
            return child;
        } else {                                 // two children
            node* suc = ptr->rchild;             // inorder successor
            while (suc->lchild != NULL) {
                suc = suc->lchild;
            }
            ptr->key = suc->key;
            ptr->info = suc->info;
            ptr->rchild = delNode(ptr->rchild, ptr->key);
        }
        return balance(ptr);
    }

    void inorderFrom(node* ptr, std::vector<V*>& list) const {
        if (ptr == NULL) {
            return;
        }
        inorderFrom(ptr->lchild, list);
        list.push_back(&ptr->info);
        inorderFrom(ptr->rchild, list);
    }

    void freeNodes(node* ptr) {
        if (ptr == NULL) {
            return;
        }
        freeNodes(ptr->lchild);
        freeNodes(ptr->rchild);
        delete ptr;
    }
};

#endif
