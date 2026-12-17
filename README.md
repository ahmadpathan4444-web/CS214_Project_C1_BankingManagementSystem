# Banking Management System

A terminal program in C++ (CS-214 DSA project). This version: **part 3 of 4, Transactions and history**.

## Run

    g++ -std=c++17 bank.cpp -o bank
    ./bank          (Windows: bank.exe)

Keep `bank_data.txt` in the same folder. The records are made up.
Admin: ID 1, PIN 1234. Account holder: ID 1001, PIN 1111.

## Features
- Admin and account holder login (3 PIN tries)
- Admin searches an account by ID
- Holder views account details
- Create, delete, activate/deactivate and list accounts
- Change PIN; account locks after 3 wrong tries
- Changes are saved, with a backup in `bank_data.bak`
- Deposit, withdraw and transfer
- Last 5 transactions and full history

## Data structures and concepts
- AVL tree (insert, search, four rotations): O(log n)
- Inheritance: `Admin` and `Account` extend `User`
- AVL deletion using the inorder successor: O(log n)
- Inorder traversal into an array: O(n)
- File writing
- Stack built on a doubly linked list: push O(1), last 5 O(1)

No graphs or hashing are used.

## Contributors
- Part 1 (Core: AVL tree, data loading and login): Ahmad Ali Pathan , 2025073
- Part 2 (Account management and saving): Fahad Waheed , 2025208
- Part 3 (Transactions and history): Abdul Rafay Siddiqui , 2025020
