# Viva notes

Read each answer with the code file open next to it. If you can explain the code in your
own words and do the live demo, you are ready.

## The project in 30 seconds

SQL Server stores everything permanently. When the program starts, it loads the data into
trees in memory, and the searches and sorting on the working screens use those trees. When something
changes, the program saves to SQL Server first and updates the trees only if the save
worked. The Reports screen and the sales chart on the Dashboard read SQL views directly.

## Live demo (about 5 minutes)

1. **New order**: type `cap`. The program visits the menu AVL tree and finds Cappuccino and Iced
   Cappuccino. Press + on a picture to add one, or click the picture to choose size, quantity and
   a note.
2. Remove it, then press **Undo**. The list of changes puts it back in the same position.
3. Choose customer Ayesha Khan, tick **Priority order**, place the order, show the receipt.
4. **Kitchen**: the new order is ahead of normal orders that came earlier. That is the priority
   queue.
5. Try to add **Caramel Macchiato**. It is refused because the syrup has nearly run out.
6. **Menu**: sort by price and set a price range. The BST does both.
7. Open `ds/AVLTree.h` and explain `insertNode` and `balance`. This is the main structure.
8. If asked for proof, run `build-vscode\tests.exe`. It puts 1000 sorted records into both
   trees. The AVL tree averages 9 comparisons for a search, and the plain BST 500.5.

## Where each structure is used

| Structure | Used for | Search | Insert | Delete |
|---|---|---|---|---|
| AVL tree | Menu, customers, ingredients, orders, phone numbers | O(log n) | O(log n) | O(log n) |
| BST | Sorted menu, price range | average O(log n), worst O(n) | same | same |
| Queue | Kitchen orders, recent activity | - | O(1) at the rear | O(1) at the front |
| Doubly linked list | Cart lines, undo | O(n) | O(n) to reach the position | O(n) to reach the position |
| Singly linked list | Order history, order items, recipes | O(n) | O(1) at the front, O(n) at the end | O(n) |

## Likely DSA questions

**Why an AVL tree and not a plain BST for the main data?**
SQL Server gives out IDs in increasing order: 1, 2, 3 and so on. A plain BST would become
one long chain with O(n) search. The AVL tree rebalances itself and stays O(log n).

**Then why use a plain BST at all?**
Only for sorting by price or popularity. The tree is built when the list is needed and then
thrown away. Those keys do not normally arrive sorted, and many items can share one key, which our
BST allows. If they ever did arrive sorted, the result would still be right, just slower.

**What is a balance factor?**
Height of the left side minus height of the right side. In an AVL tree it is always -1, 0 or 1.

**Explain the four rotations.** (`balance` in `ds/AVLTree.h`)

| Case | Example, inserted in this order | Fix |
|---|---|---|
| LL | 30, 20, 10 | One right rotation |
| RR | 10, 20, 30 | One left rotation |
| LR | 30, 10, 20 | Left rotation on the child, then right |
| RL | 10, 30, 20 | Right rotation on the child, then left |

All four end with 20 at the top. Practise drawing them on paper.

**How do you delete a node that has two children?**
We copy its in-order successor, the smallest node on the right side, into it and then remove
the successor. Every node on the way back up is rebalanced.

**How does a tree sort the menu?**
An in-order visit (left, node, right) of a search tree gives the keys in increasing order.
For high to low popularity the visit is reversed. Building takes O(n log n) on average.

**How does the price filter save work?** (`rangeFrom` in `ds/BST.h`)
If a node's price is below the minimum, everything on its left is cheaper still, so that
whole side is skipped. The same works on the right for the maximum.

**How does the kitchen decide which order is first?** (`startNextOrder` in `cafe.cpp`)
The kitchen is one priority queue made with a linked list (`PriorityQueue` in `ds/PriorityQueue.h`).
Priority orders get number 1 and normal orders 2. The smaller number is served first, and equal
numbers are served in the order they arrived.

**What is the weakness of that rule?**
If priority orders keep coming, a normal order could wait a long time. This is called
starvation. One fix would be to raise an order's priority after it has waited long enough.

**How is a name searched?** (`nameMatches` in `cafe.cpp`)
Every item in the AVL tree is visited and its name is compared with the typed text. This is
O(n), which is fine for a cafe menu and customer list.

**How is a customer found by phone number?**
A second AVL tree uses the phone number as the key and keeps the customer ID. Search is
O(log n).

**Why a doubly linked list for the cart?**
Undo has to put a removed line back in the middle. With links in both directions, adding
or removing at a node changes only its neighbours and nothing is shifted.

**How does Undo work?**
Every change is added to the end of a second linked list. Undo takes the last one and does the
opposite.

**Did you use std::map or other ready-made trees?**
No. `std::vector` is used to pass lists to the screens and for the small category list.
`std::map` appears only in the tests, to check our own trees.

## Likely database questions

**How many tables, and how are they related?**
Eleven. Orders and MenuItems are many-to-many through OrderDetails. MenuItems and
Ingredients are many-to-many through MenuItemIngredients, which is the recipe. Ingredients
to Inventory is one-to-one. A customer has many orders, and an order has one payment.

**Why is UnitPrice stored in OrderDetails when MenuItems already has a price?**
Menu prices change. The old bill must keep the price from the day of the order.

**What does the transaction protect?** (`placeOrder` in `database.cpp`)
An order writes to Orders, OrderDetails, Inventory, InventoryLog, Payments,
LoyaltyTransactions and Customers. If any step fails, everything is rolled back, so a
half-saved order cannot exist.

**Are there triggers or stored procedures?**
No. We use only simple SQL: SELECT, INSERT, UPDATE, DELETE, JOIN, GROUP BY, HAVING,
COUNT, SUM, MIN, MAX and AVG. All of it is in `database.cpp`, with a short comment on each
query. When an order is placed, `placeOrder` runs simple UPDATEs to take the ingredients
out of stock and to add the customer's points.

**The program already checks the stock. Why check again in placeOrder?**
Someone could change the stock from another PC or from SSMS after our data was loaded. So
`placeOrder` reads the stock from the database again with a SELECT before it saves.

**How is SQL injection prevented?**
Values are always sent with `?` placeholders and never joined into the SQL text.

**Is it normalised?**
Mostly, to third normal form. `Customers.LoyaltyPoints`, `Orders.Subtotal` and
`Payments.Amount` repeat values that could be calculated. They are kept on purpose, so that
bills and points can be read quickly; `placeOrder` in `database.cpp` sets them.

**Show me some queries.**
Open `queries.sql`. It has six short ones: JOIN, GROUP BY, subquery,
GROUP BY with HAVING, view and transaction. Select one at a time and press F5.

## Practice before the viva

1. Draw the AVL tree for 10, 20, 30, 40, 50, 25 on paper. The answer has 30 at the top,
   20 and 40 below it, then 10, 25 and 50.
2. Follow **Place order** from `screens.cpp` to `cafe.cpp` to `database.cpp`.
3. Change the discount to 15% in `cafe.h`, run `run.bat`, and see it work.
4. Add a menu item with a recipe, sell one, and find the stock change in Reports.
5. Split the work so each partner can explain one half, and both can explain the AVL tree.
