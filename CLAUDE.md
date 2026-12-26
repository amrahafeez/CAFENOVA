# CAFENOVA: guide for Claude

A cafe ordering and management system for one counter. Windows desktop program in C++17 with
Qt 6 Widgets, Microsoft SQL Server and CMake. It is a 3rd semester university project for two
courses at once: Data Structures and Algorithms, and Database Systems (Comsats University
Islamabad, Wah Campus). By Amra Hafeez.

The project is finished and tested. Work is now mostly setup on new PCs, small changes, and
help with the presentation and viva.

## Rules that must not be broken

0. **Only simple SQL.** The students know basic SQL only: SELECT, INSERT, UPDATE, DELETE, JOIN,
   WHERE, GROUP BY, HAVING, COUNT, SUM, MIN, MAX, AVG, DISTINCT, views and indexes. No triggers,
   stored procedures, cursors, computed columns, MERGE or correlated subqueries.

1. **Trees are the main data structures.** The teacher requires AVL trees, BSTs and similar.
   Linked lists and queues only support them. No hash tables, heaps, tries or stack classes. Do not move main data out of
   the trees, and do not replace a structure in the `ds` folder with `std::map`, `std::set`,
   `std::priority_queue` and so on. `std::vector` is fine for passing lists around.
2. **A 3rd semester student must be able to explain every line.** Prefer plain, readable code over
   clever code. No heavy templates, frameworks, design patterns or new libraries.
3. **Save to SQL Server first, then change the trees.** If the save fails, the trees stay as they
   were. Every function in `CafeSystem` that changes data works this way.
4. **All SQL used by the program is in `database.cpp`,** with `?` placeholders. Never join
   user text into SQL. Screens never contain SQL.
5. **There is no Trees screen.** One existed and was removed on purpose. Do not bring it back.
6. Login and order cancellation are not in the proposals. Do not add them unless asked.

Use short, simple English with the user and in all text on screen.

## First setup on a new PC

Check what is already there before installing. Ask the user before installing anything.

| Needed for | Program | winget id |
|---|---|---|
| Running | SQL Server 2022 Express, instance `SQLEXPRESS` | `Microsoft.SQLServer.2022.Express` |
| Running | ODBC Driver 18 for SQL Server (17 also works) | `Microsoft.msodbcsql.18` |
| Showing tables and queries | SQL Server Management Studio | `Microsoft.SQLServerManagementStudio` |
| Changing code | CMake 3.21 or newer | `Kitware.CMake` |
| Changing code | Qt 6.8.3 MinGW 64-bit and its MinGW 13.1 compiler | see below |

Qt without an account, about 2 GB (needs Python):

```
pip install aqtinstall
python -m aqt install-qt windows desktop 6.8.3 win64_mingw -O C:\Qt
python -m aqt install-tool windows desktop tools_mingw1310 -O C:\Qt
```

`run.bat` and `.vscode` expect Qt 6.12.1 with MinGW 15.1 (`C:\Qt\6.12.1\mingw_64`). For another Qt version,
change the paths at the top of `run.bat` and in `.vscode`.

VS Code: open this folder and press F5. The files in `.vscode` expect Qt 6.12.1 and SQL Server
`localhost`, and build into `build-vscode`.

Then:

1. `setup.bat` creates the `CAFENOVA` database with sample data. It refuses to run if
   that database already exists, so it cannot overwrite anything. For another server:
   `setup.bat MYPC\NAME`. It needs `sqlcmd`; without it, open `database.sql` in
   SSMS and run it.
2. `app\CAFENOVA.exe` is the older build. The new build is in `build` or `build-vscode`.
3. If the server has another name, the program asks for it and keeps it in `server.txt` next to the `.exe`.

The sample data is the same on every PC: 24 menu items, 12 customers, 64 orders. Only the dates
differ, because they are counted back from the day of setup. Screenshots show order 65, which was
placed by hand afterwards.

## Build and test

VS Code: press F5. Without VS Code: `run.bat` (builds into `build` and starts the program).

```
ctest --test-dir build-vscode --output-on-failure
```

- Expected: 249 checks, all passing. The tests create and delete their own database,
  `CAFENOVA_TEST`. They never touch `CAFENOVA`.
- Close the program before building.
- A new `.cpp` file must be added to `CMakeLists.txt`.

## Where things are

| File | Contents |
|---|---|
| `ds/AVLTree.h`, `ds/BST.h` | The two trees |
| `ds/SinglyLinkedList.h`, `ds/DoublyLinkedList.h` | Linked lists |
| `ds/Queue.h`, `ds/PriorityQueue.h` | Queues |
| `cafe.h`, `cafe.cpp` | Rules, cart and `CafeSystem`, which owns the trees |
| `database.h`, `database.cpp` | Record types, connection and every SQL query |
| `ui.h`, `widgets.cpp`, `screens.cpp` | Everything on screen (Qt) |
| `main.cpp`, `tests.cpp` | Start-up and tests |
| `database.sql`, `queries.sql` | Creates the database; demo queries |

Names follow the book "Data Structures through C in Depth": `info`, `link`, `front`, `rear`,
`lchild`, `rchild`. Headers use `#ifndef` / `#define`, not `#pragma once`.

Placing an order, the best path to read first: `OrderPage` in `screens.cpp`, then
`CafeSystem::placeOrder` in `cafe.cpp`, then `Database::placeOrder` in `database.cpp`.

## Things that are easy to get wrong

- The rule "1 point for every Rs 100" is in `cafe.h`. `Database::placeOrder` uses it too.
- Changing a `.sql` file does not change a database that already exists. Either run the changed
  part in SSMS, or delete the database in SSMS and set up again. **That deletes all data, so ask
  the user first.**
- `Orders.TotalAmount` and `OrderDetails.LineTotal` are normal columns that the program fills in.
- `OrderDetails.UnitPrice` is a copy of the price on purpose, so old bills stay correct.
- `Customers.LoyaltyPoints` must equal the sum of that customer's `LoyaltyTransactions`.
  Change both together.
- `CustomerID` is `NULL` in the database and `0` in C++ for a walk-in customer.
- Pictures are built into the `.exe`. A new one in `icons` needs a new build.

## Numbers that appear in the report, slides and notes

If one of these changes, update the documents too: 11 tables, 5 views, no stored procedures,
no triggers, 4 indexes; 31 numbered queries in the program (some have parts b, c ...) and 6 demo queries in
`queries.sql`; 249 test checks; 9.0 comparisons for the AVL tree against 500.5
for a plain BST with 1,000 sorted records.

`FINAL/CAFENOVA_Demo_Queries.sql` is a copy of `queries.sql`. Keep them the same.
