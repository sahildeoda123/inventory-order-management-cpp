# Inventory & Order Management System

A console-based Inventory and Order Management System developed using **C++17 and SQLite**. This project demonstrates object-oriented programming, data structures, database management, SQL queries, and transaction handling.

## Key Features

- Add, view, update, delete, and search products.
- Sort products by name, price, and stock.
- Place customer orders with automatic stock validation.
- Update inventory using database transactions.
- View complete customer order history.
- Generate sales reports and revenue summaries.
- Identify products with low stock.
- Maintain relational database integrity using primary keys, foreign keys, and indexes.

## Technologies Used

- **Programming Language:** C++17
- **Database:** SQLite 3
- **Build System:** CMake
- **Build Tool:** Ninja
- **Development Environment:** Visual Studio Code, MSYS2

## Project Structure

```text
Cpp_Inventory_Order_Management/
│
├── CMakeLists.txt
├── README.md
│
├── database/
│   └── schema.sql
│
└── src/
    └── main.cpp
```

## Installation and Setup

### Prerequisites

- C++17 compatible compiler
- CMake 3.16 or later
- SQLite 3 development library
- Visual Studio Code (recommended)

### Windows Setup (MSYS2 UCRT64)

Install the required packages:

```bash
pacman -S --needed mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-cmake mingw-w64-ucrt-x86_64-ninja mingw-w64-ucrt-x86_64-sqlite3
```

### Build the Project

Open the project directory in the terminal and execute:

```bash
cmake -S . -B build -G Ninja -DCMAKE_PREFIX_PATH=C:/msys64/ucrt64
```

Compile the application:

```bash
cmake --build build
```

Run the application:

```bash
./build/inventory_app.exe
```

### Linux Build

```bash
cmake -S . -B build
cmake --build build
./build/inventory_app
```

## Database Design

The application uses three relational database tables:

| Table         | Purpose                                               |
| ------------- | ----------------------------------------------------- |
| `products`    | Stores product details and available stock            |
| `orders`      | Stores customer order information                     |
| `order_items` | Stores products and quantities associated with orders |

The application uses SQLite transactions to ensure that order creation and inventory updates are handled consistently. If an operation fails, the transaction can be rolled back.

## SQL Concepts Demonstrated

- Database creation and table management
- INSERT, SELECT, UPDATE, and DELETE
- Primary keys and foreign keys
- JOIN operations
- GROUP BY and aggregate functions
- SUM and COUNT
- Database indexes
- Transactions: BEGIN, COMMIT, and ROLLBACK

## Skills Demonstrated

- Object-Oriented Programming (OOP)
- C++ Programming
- Data Structures and Algorithms
- STL Containers and Algorithms
- SQL and Relational Database Management
- Database Transaction Management
- Problem Solving and Debugging

## Project Testing

Successfully tested the following application workflows:

- Product creation and listing
- Customer order placement
- Automatic inventory updates
- Order history retrieval
- Sales report generation
- Data persistence after restarting the application

## Interview Explanation

"I developed an Inventory and Order Management System using C++17 and SQLite. The application allows users to manage products, place customer orders, track inventory, and generate sales reports. I implemented object-oriented programming concepts, STL algorithms, and relational database operations. One important feature is transaction-based order processing, which ensures that customer orders and stock updates remain consistent."

## Future Enhancements

- User authentication and role-based access.
- Graphical user interface using C#/.NET.
- Unit testing and automated validation.
- CSV import and export functionality.
- REST API integration.

---

**Developed as a practical project to strengthen C++, SQL, database management, and problem-solving skills.**
