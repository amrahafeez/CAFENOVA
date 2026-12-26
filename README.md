# CAFENOVA

A cafe ordering system in C++ with Qt windows and a SQL Server database.

By **Amra Hafeez**.

## Run it

- **VS Code:** open this folder and press **F5**.
- **Without VS Code:** double-click `run.bat`.

The `CAFENOVA` database must exist. If it does not, double-click `setup.bat` once.

## Files

| File | What is inside |
|---|---|
| `ds/AVLTree.h`, `ds/BST.h` | The two trees |
| `ds/SinglyLinkedList.h`, `ds/DoublyLinkedList.h` | Linked lists |
| `ds/Queue.h`, `ds/PriorityQueue.h` | Queues |
| `cafe.h`, `cafe.cpp` | Cart, menu, customers, stock, orders, kitchen |
| `database.h`, `database.cpp` | Records and every SQL query |
| `ui.h`, `widgets.cpp`, `screens.cpp` | The Qt windows |
| `main.cpp` | Starts the program |
| `tests.cpp` | Checks that everything works |
| `database.sql`, `queries.sql` | Creates the database, and demo queries |

## Which structure does what

| Structure | Used for | Book chapter |
|---|---|---|
| AVL tree | Menu, customers, ingredients, orders, phone numbers | Tree |
| Binary search tree | Sort by price or popularity, price range | Tree |
| Priority queue (linked list) | Kitchen: priority orders first, then oldest | Stack and Queue |
| Queue (linked list) | Last 12 activities | Stack and Queue |
| Doubly linked list | Cart lines and Undo | Linked List |
| Singly linked list | Order history, order items, recipes | Linked List |

## For the viva

- The names `info`, `link`, `front`, `rear`, `lchild`, `rchild` follow *Data Structures through C in Depth*.
- The book uses C (`malloc`, `free`). We use C++ (`new`, `delete`) because records hold text.
- `template <class T>` means "the same structure works for any type of record".
- `stdio.h` is used for reading and writing the server name, formatting numbers and printing test results.
- The scanned copy of the book does not have the AVL pages (228 to 298), so study AVL
  rotations from another source too: Left-Left, Right-Right, Left-Right, Right-Left (`balance` in `ds/AVLTree.h`).
