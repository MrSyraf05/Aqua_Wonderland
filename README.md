# Aqua Wonderland Management System

Aqua Wonderland Management System is a C++-based management application developed to simplify and improve the daily operations of a water park. The system integrates several important management functions into one application, helping administrators manage ticket reservations, sales transactions, inventory, staff schedules, and operational reports more efficiently.

The project uses MySQL for database management, allowing the system to store, retrieve, update, and manage operational data.

## Project Overview

Managing a water park involves multiple operational activities, including ticket sales, customer reservations, product sales, stock monitoring, employee scheduling, and business reporting.

Aqua Wonderland provides an integrated management solution that brings these activities together in a centralized system. Instead of managing each operation separately, staff can use the system to handle different administrative tasks more efficiently.

## Main Modules

### 1. Ticketing & Reservation Management
Handles the management of water park tickets and customer reservations.

Key functions:
- Manage ticket information.
- Handle ticket bookings and reservations.
- Record ticket transactions.
- Maintain reservation records.

### 2. Point of Sale (POS) Management
Manages sales transactions for products and services within the water park.

Key functions:
- Record customer purchases.
- Process sales transactions.
- Calculate transaction totals.
- Maintain sales records.

### 3. Inventory Management
Helps monitor and manage the water park's available stock.

Key functions:
- Manage inventory records.
- Monitor product stock levels.
- Update inventory information.
- Support stock monitoring and control.

### 4. Staff Scheduling Management
Organizes employee schedules and work assignments.

Key functions:
- Manage staff information.
- Create and manage staff schedules.
- Organize employee working days and shifts.
- Maintain staff scheduling records.

### 5. Reports & Analytics
Provides an overview of operational information to support management decisions.

Key functions:
- Generate operational reports.
- Review sales information.
- Monitor inventory information.
- Provide management insights through recorded system data.

## Technologies Used

| Technology | Purpose |
|---|---|
| C++ | Main programming language |
| MySQL | Relational database management |
| XAMPP | Local database server environment |
| MySQL Connector/C++ | Communication between C++ application and MySQL |
| Microsoft Visual Studio | Development environment |
| SQL | Database queries and operations |

## System Architecture

The application follows a database-driven approach:

1. **User Interaction:** Users interact with the system through its application interface.
2. **Application Logic:** C++ processes user inputs and executes the required operations.
3. **Database Connection:** MySQL Connector/C++ establishes communication between the application and the database.
4. **Database Management:** MySQL stores and manages the system's information.
5. **Data Retrieval:** The application retrieves stored information and displays the results to users.

## Database

The system uses MySQL as its database management system.

The database is responsible for storing information related to the different management modules, including:

- Ticket and reservation records.
- Sales transactions.
- Inventory information.
- Staff information.
- Staff scheduling records.

The database allows the application to maintain persistent records instead of relying on temporary application data.

## Installation and Setup

### Prerequisites

Before running the application, ensure that you have installed:

- Microsoft Visual Studio
- XAMPP
- MySQL Server
- MySQL Connector/C++ 

### Step 1: Clone the Repository

```bash
git clone https://github.com/MrSyraf05/Aqua_Wonderland.git
```

### Step 2: Start MySQL Server

1. Open XAMPP Control Panel.
2. Start the MySQL service.
3. Ensure that the database server is running.

### Step 3: Configure the Database

1. Open phpMyAdmin or your preferred MySQL database management tool.
2. Create the database required by the application.
3. Import or execute the project's SQL database script, if provided.
4. Configure the database connection settings in the C++ source code.

Make sure the database name, username, password, hostname, and port match your local MySQL configuration.

### Step 4: Configure MySQL Connector/C++

Ensure that MySQL Connector/C++ is properly installed and configured in Microsoft Visual Studio.

Configure the required:
- Include directories.
- Library directories.
- Linker dependencies.

### Step 5: Open the Project

1. Navigate to the cloned repository.
2. Open `Aqua_Wonderland.sln` using Microsoft Visual Studio.
3. Ensure the project dependencies and database connection settings are configured.
4. Build the solution.
5. Run the application.

## Project Structure

```text
Aqua_Wonderland/
│
├── Aqua_Wonderland/
│   └── Application source files
│
├── Aqua_Wonderland.sln
├── .gitignore
├── .gitattributes
├── LICENSE.txt
└── README.md
```

*Note: The internal source file structure may vary depending on the latest project version.*

## Project Objectives

The main objectives of Aqua Wonderland Management System are:

- To centralize different water park management operations into one application.
- To improve the efficiency of ticketing and reservation processes.
- To simplify sales transactions and inventory monitoring.
- To organize employee scheduling and work assignments.
- To maintain structured and persistent operational records.
- To support management decisions through reports and analytics.

## Future Improvements

Potential improvements include:

- Online ticket booking and reservation.
- Customer account management.
- Automated low-stock notifications.
- Advanced sales analytics and visualization.
- Improved user interface and user experience.
- Role-based access control for different staff members.

## Project Information

| Information | Details |
|---|---|
| Project Name | Aqua Wonderland Management System |
| Project Type | Management System |
| Programming Language | C++ |
| Database | MySQL |
| Development Environment | Microsoft Visual Studio |
| Database Environment | XAMPP |
| License | Apache License 2.0 |

## License

This project is licensed under the Apache License 2.0. See [LICENSE.txt](LICENSE.txt) for more information.

---

**Aqua Wonderland Management System**  
A centralized solution for managing water park operations.
