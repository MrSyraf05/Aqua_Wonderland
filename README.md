# Aqua Wonderland Management System

**A C++ and MySQL-Based Water Park Management System**

## Overview

Aqua Wonderland Management System is a database-driven application developed using C++ and MySQL to manage the daily operations of a water park.

The system was developed to address common operational challenges associated with manual record-keeping, ticket reservations, sales transactions, inventory monitoring, and staff management.

It integrates five main management modules and a user authentication system into one centralized application. The system supports CRUDS operations (Create, Read, Update, Delete, and Search), automated financial calculations, inventory monitoring, and report generation.

The main goal is to improve operational efficiency, maintain accurate records, simplify administrative tasks, and support better management decision-making.

## Key Features

### 1. User Authentication and Account Management
- User login and authentication.
- Admin and customer account roles.
- Staff account creation and management.
- User account activation and deactivation.
- Account information stored in MySQL.

### 2. Ticketing and Reservation Management
Manage customer information, ticket types, discounts, and ticket reservations.

Features:
- Register and manage customer information.
- Create new tickets with automatically generated ticket IDs.
- Select ticket types based on age categories.
- Apply available discounts.
- Support walk-in and online purchase classifications.
- View all ticket records.
- Update ticket information.
- Cancel tickets and record cancellation reasons.
- Search tickets by customer name.
- Search tickets by date range.
- Track ticket statuses (Valid, Used, and Cancelled).

### 3. Point-of-Sale (POS) Management
Manage food, beverages, merchandise, and other retail transactions.

Features:
- Record product sales transactions.
- Select products from available inventory.
- Calculate transaction totals automatically.
- Apply percentage-based discounts.
- Support cash, card, and online payment methods.
- Associate transactions with staff members.
- Maintain sales transaction records.
- Update inventory quantities following sales.

### 4. Inventory Management
Monitor and manage the products and stock available within the water park.

Features:
- Add new products.
- View product information.
- Update product details and stock quantities.
- Delete products when permitted.
- Search products by name and category.
- Monitor available stock levels.
- Identify low-stock products.
- Detect out-of-stock products.
- Calculate inventory valuation.
- Prevent deletion of products associated with existing sales records.

### 5. Staff Management
Manage employee information and staff-related administrative activities.

Features:
- Register new staff members.
- View staff information.
- Update employee records.
- Manage staff roles and departments.
- Maintain contact information.
- Record salary and employment information.
- Maintain staff scheduling information.
- Create user accounts associated with staff members.

### 6. Reports and Analytics
Generate operational and financial information to support management decisions.

Features:
- Daily revenue reports.
- Ticket sales analysis.
- Product sales analysis.
- Top-selling product reports.
- Revenue summaries.
- Inventory valuation.
- Stock status monitoring.
- Customer spending and loyalty information.

## Database Design

The application uses MySQL as its relational database management system.

Database name:

`aqua_wonderland`

The database contains the following main tables:

| Table | Description |
|---|---|
| customers | Stores customer information and loyalty records. |
| users | Stores login credentials and account roles. |
| staff | Stores employee information and schedules. |
| tickets | Stores ticket purchases and reservation records. |
| ticket_types | Stores ticket categories, prices, and age ranges. |
| discount_types | Stores available discounts and their conditions. |
| products | Stores product details and inventory quantities. |
| sales | Stores POS transactions and sales information. |
| audit_log | Stores audit information about system activities. |

### Database Relationships

The system uses primary keys and foreign keys to maintain relationships between records.

Examples:
- A customer can have multiple ticket records.
- Each ticket is associated with a ticket type.
- A ticket can reference an applicable discount.
- Each sale is associated with a product.
- Sales transactions can be associated with staff members.
- User accounts can be linked to customer or staff records.

The database also uses generated columns to calculate transaction totals automatically.

## CRUDS Operations

The system implements five fundamental database operations:

| Operation | Description |
|---|---|
| Create | Add new records to the database. |
| Read | Retrieve and display stored records. |
| Update | Modify existing records. |
| Delete | Remove records when deletion rules permit. |
| Search | Find records using specified search criteria. |

These operations are used throughout the management modules to provide structured data management.

## Technologies Used

| Technology | Purpose |
|---|---|
| C++ | Main application development language. |
| MySQL | Relational database management. |
| MySQL C API | Database connectivity and query execution. |
| XAMPP | Local MySQL server environment. |
| phpMyAdmin | Database administration and management. |
| Microsoft Visual Studio | C++ development environment. |
| SQL | Database creation, queries, and management. |

## System Architecture

The system follows a centralized database architecture.

```text
       USER
        |
        v
  USER AUTHENTICATION
        |
        v
  AQUA WONDERLAND
  MANAGEMENT SYSTEM
        |
        v
  C++ APPLICATION
        |
        +----------------------+
        |          |           |
        v          v           v
     Ticketing    POS      Inventory
        |          |           |
        +----------+-----------+
                   |
                   v
             Staff Management
                   |
                   v
            Reports & Analytics
                   |
                   v
             MySQL Database
                   |
                   v
            Stored Records
```

The C++ application communicates with the MySQL database through the MySQL C API. Database queries are used to retrieve, insert, update, and delete information according to the selected operations.

## Installation and Setup

### Prerequisites

Install the following software before running the application:

- Microsoft Visual Studio
- XAMPP
- MySQL Server
- MySQL C API development libraries and dependencies

### 1. Clone the Repository

```bash
git clone https://github.com/MrSyraf05/Aqua_Wonderland.git
```

Navigate to the project directory:

```bash
cd Aqua_Wonderland
```

### 2. Configure MySQL

1. Open XAMPP Control Panel.
2. Start the MySQL service.
3. Open phpMyAdmin.
4. Create or import the `aqua_wonderland` database.

### 3. Import the Database

Use the SQL database script provided with the project.

The script creates the database tables, relationships, indexes, views, and sample records.

Execute the SQL script using phpMyAdmin or MySQL command-line tools.

### 4. Configure Database Connection

The application uses the following database connection configuration:

| Setting | Configuration |
|---|---|
| Host | localhost |
| Username | root |
| Password | Local MySQL configuration |
| Database | aqua_wonderland |
| Port | 3306 |

Update the connection settings in the C++ source code if your local MySQL configuration is different.

### 5. Open and Run the Application

1. Open the project using Microsoft Visual Studio.
2. Ensure that the MySQL C API libraries are correctly configured.
3. Build the C++ project.
4. Ensure the MySQL service is running.
5. Execute the application.

## Project Objectives

The project aims to:

- Develop an integrated water park management application.
- Automate ticketing and reservation operations.
- Simplify retail sales and POS transactions.
- Improve inventory monitoring and stock management.
- Organize staff information and scheduling.
- Implement CRUDS database operations.
- Perform automated financial calculations.
- Generate reports to support management decisions.

## Future Improvements

Potential enhancements include:

- Online ticket booking through a web application.
- QR code ticket generation and verification.
- Online payment gateway integration.
- Improved graphical dashboard and data visualization.
- Automated staff attendance tracking.
- Advanced inventory forecasting.
- PDF and Excel report exports.
- Mobile application integration.
- Enhanced security and password encryption.

## Project Information

| Item | Details |
|---|---|
| Project Name | Aqua Wonderland Management System |
| Project Type | Water Park Management System |
| Programming Language | C++ |
| Database | MySQL |
| Database Connectivity | MySQL C API |
| Development Environment | Microsoft Visual Studio |
| Local Server | XAMPP |
| Main Operations | CRUDS |
| Academic Institution | Universiti Teknikal Malaysia Melaka (UTeM) |

## Repository

GitHub: https://github.com/MrSyraf05/Aqua_Wonderland

## License

This project is distributed under the Apache License 2.0. Refer to `LICENSE.txt` for further information.

---

**Aqua Wonderland Management System**

*Improving Water Park Operations Through Centralized Digital Management.*
