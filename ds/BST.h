// BINARY SEARCH TREE
// Smaller keys go left. Bigger and equal keys go right.
#ifndef BST_H
#define BST_H
#include <stdio.h>
#include <vector>      // only used to hand a list of records to the screens

// Used to sort the menu by price or popularity, and for the price range.
// K is the type of the key, V is the type of the record stored with it.
template <class K, class V>
class BST {
public:
    struct node {
        K key;           // used to compare
        V info;          // the record
        node* lchild;    // left child
        node* rchild;    // right child
    };

    BST() {
        root = NULL;
        comparisons = 0;
    }

    ~BST() {
        freeNodes(root);
    }

    void insert(const K& key, const V& info) {
        node* tmp = new node;
        tmp->key = key;
        tmp->info = info;
        tmp->lchild = NULL;
        tmp->rchild = NULL;

        // Go down the tree to find the parent of the new node.
        node* parent = NULL;
        node* ptr = root;
        while (ptr != NULL) {
            parent = ptr;
            if (key < ptr->key) {
                ptr = ptr->lchild;
            } else {
                ptr = ptr->rchild;
            }
        }

        if (parent == NULL) {
            root = tmp;                  // the tree was empty
        } else if (key < parent->key) {
            parent->lchild = tmp;
        } else {
            parent->rchild = tmp;
        }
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

    // Deletes one node with this key. Returns false if there is none.
    bool del(const K& key) {
        if (find(key) == NULL) {
            return false;
        }
        root = delNode(root, key);
        return true;
    }

    // Smallest key first: left, node, right.
    void inorder(std::vector<V>& list) const {
        inorderFrom(root, list);
    }

    // Biggest key first: right, node, left.
    void reverseInorder(std::vector<V>& list) const {
        reverseFrom(root, list);
    }

    // Only the keys from low to high.
    void range(const K& low, const K& high, std::vector<V>& list) const {
        rangeFrom(root, low, high, list);
    }

    int height() const {
        return heightOf(root);
    }

    // How many nodes the last search looked at.
    int lastComparisons() const {
        return comparisons;
    }

private:
    node* root;
    mutable int comparisons;     // "mutable" lets find() change it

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
        return ptr;
    }

    int heightOf(node* ptr) const {
        if (ptr == NULL) {
            return 0;
        }
        int left = heightOf(ptr->lchild);
        int right = heightOf(ptr->rchild);
        if (left > right) {
            return left + 1;
        }
        return right + 1;
    }

    void inorderFrom(node* ptr, std::vector<V>& list) const {
        if (ptr == NULL) {
            return;
        }
        inorderFrom(ptr->lchild, list);
        list.push_back(ptr->info);
        inorderFrom(ptr->rchild, list);
    }

    void reverseFrom(node* ptr, std::vector<V>& list) const {
        if (ptr == NULL) {
            return;
        }
        reverseFrom(ptr->rchild, list);
        list.push_back(ptr->info);
        reverseFrom(ptr->lchild, list);
    }

    void rangeFrom(node* ptr, const K& low, const K& high, std::vector<V>& list) const {
        if (ptr == NULL) {
            return;
        }
        if (ptr->key >= low) {                       // smaller keys may fit too
            rangeFrom(ptr->lchild, low, high, list);
        }
        if (ptr->key >= low && ptr->key <= high) {   // this key is in the range
            list.push_back(ptr->info);
        }
        if (ptr->key <= high) {                      // bigger keys may fit too
            rangeFrom(ptr->rchild, low, high, list);
        }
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
