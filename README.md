# RouteWise – Smart Delivery and Route Optimization System

A console-based C++ courier management system built for **CL2001 – Data Structures Lab** (FAST-NUCES).
It manages customers, parcels, normal and urgent deliveries, delivery history, undo, fast parcel tracking and route planning across a city road network.

Every data structure is **implemented from scratch** — no STL containers (`vector`, `queue`, `map`, `priority_queue`, …) are used.

---

### Features

- Register customers and parcels (dynamic memory, unique-ID checks)
- Fast parcel lookup by tracking ID using a **hash table with linear probing**
- Normal deliveries served in arrival order (**queue**, FIFO)
- Urgent deliveries served by priority, ties broken by arrival order (**min-heap**)
- Mark parcels delivered and keep a **delivery history** (linked list)
- **Undo** the last status change (stack, LIFO)
- Ordered parcel index with **BST** and self-balancing **AVL tree**, with height comparison
- City road network as a weighted **graph** (adjacency list + adjacency matrix), loaded from `network.txt`
- Add locations and roads at runtime
- **BFS** and **DFS** traversal with reachability check
- Shortest delivery route with **Dijkstra's algorithm**
- Minimum-cost network with **Prim's MST**
- System statistics and input error handling

## Data Structures and Algorithms

| Structure / Algorithm | Used For |
| --- | --- |
| Singly Linked List | Customer records, delivery history |
| Hash Table (linear probing, size 101) | Parcel lookup by tracking ID |
| Queue (linked list) | Normal deliveries, BFS |
| Binary Min-Heap (array) | Urgent deliveries (priority + arrival order) |
| Stack (linked list) | Undo last status change |
| Binary Search Tree | Ordered parcel index |
| AVL Tree (LL, RR, LR, RL rotations) | Balanced parcel index |
| Graph – Adjacency List & Matrix | City road network |
| BFS / DFS | Network traversal and reachability |
| Dijkstra | Shortest delivery route |
| Prim | Minimum spanning tree |

## Time Complexity

| Operation | Complexity |
| --- | --- |
| Parcel search / insert (hash table) | O(1) average, O(n) worst |
| Find customer (linked list) | O(n) |
| Enqueue / dequeue normal request | O(1) |
| Insert / extract urgent request (heap) | O(log n) |
| Push / pop undo record | O(1) |
| BST insert / search | O(log n) average, O(n) worst (sorted IDs) |
| AVL insert / search | O(log n) |
| BFS / DFS | O(V + E) |
| Dijkstra (array version) | O(V²) |
| Prim's MST (array version) | O(V²) |

## Project Structure

```
RouteWise/
├── RouteWise.cpp      # complete source code
├── network.txt        # sample city road network
└── README.md
```

## How to Compile and Run

**Using g++ (Windows / Linux / macOS):**

```bash
g++ -std=c++17 -o routewise RouteWise.cpp
./routewise          # Linux / macOS
routewise.exe        # Windows
```

**Using Visual Studio:** create an empty C++ Console project, add `RouteWise.cpp`, place `network.txt` in the project folder, then press **Ctrl + F5**.

> If `network.txt` is missing, the program creates the default network automatically.

## Sample Dataset

`network.txt` contains 8 locations and 9 two-way roads:

```
Warehouse – City Center (5 km)          City Center – Hospital (8 km)
Warehouse – Industrial Area (7 km)      University – Airport (7 km)
City Center – University (6 km)         Hospital – Residential Area (5 km)
City Center – Railway Station (4 km)    Railway Station – Residential Area (6 km)
Industrial Area – Airport (12 km)
```

The program also preloads 3 customers (101–103) and 5 parcels (1001–1005) with different priorities for demonstration.

**Example result:** Warehouse → City Center → University → Airport = **18 km** (shortest route).
**Example results:**
- Shortest route (Dijkstra): Warehouse → City Center → University → Airport = **18 km**
- Minimum Delivery Network (Prim's MST): Total minimum network cost = **40 km**

## Team

| Member | Roll No. | Responsibility |
| --- | --- | --- |
| Muhammad Hadi | 25F-3104 | Customer & Parcel Management – linked lists, hash table |
| Zohaib Hassan | 25F-6044 | Delivery Management – queue, min-heap, undo stack |
| Muhammad Haris Altaf | 25F-3010 | Trees & Graph Traversal – BST, AVL, graph, BFS, DFS |
| Aurangzaib | 25F-6535 | Route Algorithms & Integration – Dijkstra, Prim's MST, main menu |
