# Updated data structures table (DSA proposal)

The teacher asked for trees as the main data structures. The submitted proposal had
lists, arrays and queues in that role. Trees now hold the main data, and linked lists and
queues do the supporting work.

## Main data structures

| Data structure | Application | File |
|---|---|---|
| AVL tree | Menu items, customers, ingredients and orders by ID; customers by phone number | `AVLTree.h` |
| Binary search tree | Sorting the menu by price or popularity, and the price range filter | `BST.h` |

## Supporting data structures

| Data structure | Application | File |
|---|---|---|
| Doubly linked list | Shopping cart lines and Undo | `DoublyLinkedList.h` |
| Singly linked list | Order history, items of an order, recipes, orders being cooked | `SinglyLinkedList.h` |
| Queue | Kitchen orders (priority and normal), recent activity | `Queue.h` |

## What moved

| Item | Proposal | Now | Why |
|---|---|---|---|
| Customers | Singly linked list | AVL tree | Search is O(log n) instead of O(n) |
| Menu items | Array and hash table | AVL tree | Fast search that also keeps the items in order |
| Kitchen orders | Circular queue and priority queue | Two linked queues | Priority orders first, then oldest first |

## Other additions to mention

- Tools: Qt 6 Widgets and CMake are used but are not in either proposal.
- Database: an 11th table, `InventoryLog`, was added. The Database proposal promises "inventory update records" but lists no table for them.
