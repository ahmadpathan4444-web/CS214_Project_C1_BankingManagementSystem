# CS214 Project C1: Banking Management System

# Banking Management System

A terminal program in C++ (CS-214 DSA project). This version: **part 1 of 4, Core: AVL tree, data loading and login**.

## Run

    g++ -std=c++17 bank.cpp -o bank
    ./bank          (Windows: bank.exe)

Keep `bank_data.txt` in the same folder. The records are made up.
Admin: ID 1, PIN 1234. Account holder: ID 1001, PIN 1111.

## Features
- Admin and account holder login (3 PIN tries)
- Admin searches an account by ID
- Holder views account details

## Data structures and concepts
- AVL tree (insert, search, four rotations): O(log n)
- Inheritance: `Admin` and `Account` extend `User`

No graphs or hashing are used.

## Contributors
- Part 1 (Core: AVL tree, data loading and login): Ahmad Ali, 2025073
