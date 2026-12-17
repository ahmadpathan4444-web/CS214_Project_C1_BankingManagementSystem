# CS214 Project C1: Banking Management System

A terminal program in C++ (CS-214 DSA project). This version: **part 2 of 4, Account management and saving**.

## Run

    g++ -std=c++17 bank.cpp -o bank
    ./bank          (Windows: bank.exe)

Keep `bank_data.txt` in the same folder. The records are made up.
Admin: ID 1, PIN 1234. Account holder: ID 1001, PIN 1111.

**Run this part on a copy of the data file:** saving removes transaction lines.

## Features
- Admin and account holder login (3 PIN tries)
- Admin searches an account by ID
- Holder views account details
- Create, delete, activate/deactivate and list accounts
- Change PIN; account locks after 3 wrong tries
- Changes are saved, with a backup in `bank_data.bak`

## Data structures and concepts
- AVL tree (insert, search, four rotations): O(log n)
- Inheritance: `Admin` and `Account` extend `User`
- AVL deletion using the inorder successor: O(log n)
- Inorder traversal into an array: O(n)
- File writing

No graphs or hashing are used.

## Contributors
- Part 1 (Core: AVL tree, data loading and login): Ahmad Ali, 2025073
- Part 2 (Account management and saving): Fahad Waheed, 2025208
