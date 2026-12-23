# CUI Smart Study Space Finder & Automatic Room Allocation System

A **procedural C++ command-line (CLI) application** developed for **CSC211 — Data Structures & Algorithms** at **COMSATS University Islamabad (CUI)** that helps students find, filter, and reserve the nearest available study space or classroom on campus.

Every core data structure and algorithm is **implemented manually from scratch** without OOP (`class`, member functions, `template`) and without any C++ STL containers (`vector`, `list`, `queue`, `stack`, `map`, `unordered_map`, `set`, `algorithm`).

---

## Course & Team Information

| Field | Details |
| :--- | :--- |
| **University** | COMSATS University Islamabad (Islamabad Campus) |
| **Department** | Department of Computer Science |
| **Course** | CSC211 — Data Structures & Algorithms (Lab Final Project) |
| **Submitted By** | **Syed Hassan Raza** (`SP25-BED-090`) & **Syed Adan Haider** (`SP25-BED-118`) |
| **Course Instructor** | Ms. Manahil Khan |
| **Language & Style** | C++17 (Purely Procedural — Plain `struct`s + Standalone Functions) |
| **Repository** | `https://github.com/syd-hassan-rza/CUI-Smart-Study-Space-Finder` |

---

## Design Principles & Constraints

- **No Object-Oriented Programming (OOP):** Zero `class` definitions, zero constructors/destructors, zero member functions inside `struct`, zero inheritance, and zero templates.
- **No Built-in DSA Libraries:** Uses **only** `<iostream>`, `<fstream>`, and `<string>`. Even table column alignment uses a custom 4-line `pad(text, width)` helper instead of `<iomanip>`.
- **Viva-Friendly Lab Manual Style:** Every structure directly mirrors the CSC211 Lab Manual (`adjMatrix` for Lab 11, `H[]` heap with `heapSize = -1` for Lab 10, `roomId % 10` chaining for Lab 13, `resFirst`/`resLast` pointers for Lab 02, `qFront`/`qRear` FIFO queue for Lab 06, and recursive capacity BST for Lab 07).
- **External Map Data:** The campus graph is loaded dynamically at runtime from `campus_map.txt` (not hardcoded).
- **Clean Memory Management:** Every dynamically allocated node (`HashNode`, `BSTNode`, `ReservationNode`, `WaitNode`) is freed via `cleanup()` and `freeBST()` before program exit.

---

## Features & Interactive Workflow

The CLI presents a clean **4-option main menu**:

1. **Find & Reserve Nearest Room (`Dijkstra` + `Min Heap`)**
   - Prompts for your **current campus location** (`0`–`6`), **time slot** (`1`–`3`), **group size** (`1`–`120`), **projector requirement** (`y/n`), and **whiteboard requirement** (`y/n`).
   - Runs **Dijkstra's algorithm** from your starting location to compute shortest walking distances and paths to every building.
   - Inserts every matching room into a **Min Heap** keyed by walking distance (`dist[rooms[i].building]`).
   - Pops the **closest matching room** (`extractMin()`):
     - If **VACANT**: Displays room details, walking distance, and route, then lets you confirm booking (entering **student name** and **registration number**).
     - If **FULL** (`FULL (class)` or `RESERVED`): Offers a **3-way branch**:
       1. Reserve the **next available time slot** in the same room (`findNextVacantSlot`).
       2. Find the **next nearest available room** (continues calling `extractMin()` until a vacant matching room is found).
       3. Join the **FIFO Waiting List** (`enqueue`).
2. **Search Rooms (`Hash Table` / `BST`)**
   - **Sub-option 1 — Search by Room ID (Hash Table, `id % 10`):** Jumps directly to bucket `roomId % 10`, displays the room's bucket index, facilities, and 3-slot schedule, and lets you reserve a free slot or take the next slot / join the waiting list if full.
   - **Sub-option 2 — Search by Minimum Capacity (BST):** Performs an in-order traversal of the capacity BST (skipping left subtrees where `capacity < minCap`) and displays matching rooms sorted from smallest to largest capacity for the chosen time slot.
3. **View & Cancel Reservations (`Linked List` + `Queue Auto-Assign`)**
   - Displays all active reservations in an aligned table (`ResID`, `Room`, `Slot`, `Student`, `Reg No.`, `Group`).
   - Cancels a chosen `ResID` from the singly linked list.
   - Immediately checks the FIFO waiting queue (`dequeueForRoom()`):
     - If a student is waiting for that room & slot, it **automatically reserves the room** for them as a new Reservation ID.
     - Otherwise, it marks the slot back to **`VACANT`**.
4. **View Rooms by Building & Waiting List**
   - Lets you choose a building (`1`–`6`) to view all of its rooms on one neatly aligned screen (`ID`, `Code`, `Cap`, `Proj`, `WB`, `Morning`, `Midday`, `Afternoon`).
   - Displays the current global **FIFO Waiting List** right underneath.

### Double-Booking Prevention
Inside `reserveRoom()`, availability is **re-checked immediately** (`rooms[idx].slots[slot] == SLOT_VACANT`) right before confirming and saving a reservation, ensuring a room cannot be booked twice for the same time slot.

---

## Campus Graph Model (`campus_map.txt`)

Each line of `campus_map.txt` is an undirected weighted edge in the format:

```text
u v distance_m
```

### Campus Nodes

| Index | Building Name | Bookable Rooms |
| :---: | :--- | :---: |
| `0` | Main Gate | `0` (starting point only) |
| `1` | AB1 (Engineering) | `10` (`101`–`110`) |
| `2` | AB2 (Computer Science) | `10` (`201`–`210`) |
| `3` | Physics Block | `10` (`301`–`310`) |
| `4` | Junaid Zaidi Library | `3` (`401`–`403`, studio rooms) |
| `5` | AB3 (Biosciences) | `10` (`501`–`510`) |
| `6` | Mathematics Block | `10` (`601`–`610`) |

### Campus Graph Diagram (Mermaid)

```mermaid
graph LR
    N0["0: Main Gate"] ---|"130 m"| N1["1: AB1 (Engineering)"]
    N0 ---|"250 m"| N2["2: AB2 (CS)"]
    N1 ---|"60 m"| N2
    N1 ---|"25 m"| N3["3: Physics Block"]
    N2 ---|"40 m"| N3
    N2 ---|"130 m"| N4["4: Library"]
    N2 ---|"255 m"| N5["5: AB3 (Biosciences)"]
    N4 ---|"215 m"| N5
    N5 ---|"100 m"| N6["6: Math Block"]
    N4 ---|"285 m"| N6
```

### Shortest Walking Distances from `Main Gate (0)` (Computed by Dijkstra)

| Destination | Shortest Distance | Shortest Path |
| :--- | :---: | :--- |
| `0` — Main Gate | `0 m` | `Main Gate` |
| `1` — AB1 (Engineering) | `130 m` | `Main Gate -> AB1 (Engineering)` |
| `3` — Physics Block | `155 m` | `Main Gate -> AB1 (Engineering) -> Physics Block` |
| `2` — AB2 (Computer Science) | `190 m` | `Main Gate -> AB1 (Engineering) -> AB2 (Computer Science)` |
| `4` — Junaid Zaidi Library | `320 m` | `Main Gate -> AB1 -> AB2 -> Junaid Zaidi Library` |
| `5` — AB3 (Biosciences) | `445 m` | `Main Gate -> AB1 -> AB2 -> AB3 (Biosciences)` |
| `6` — Mathematics Block | `545 m` | `Main Gate -> AB1 -> AB2 -> AB3 -> Mathematics Block` |

> **Note:** Notice how Dijkstra finds the **190 m** route `Main Gate -> AB1 -> AB2` instead of taking the longer **250 m** direct edge `Main Gate -> AB2`.

---

## Sample Room Catalog & Timetables (53 Rooms)

> All room counts, facilities, and timetables are deterministic **SAMPLE DATA** generated in `loadRooms()`.

### Daily Time Slots

| Slot # | Label |
| :---: | :--- |
| `1` | `Morning (08:30-10:30)` |
| `2` | `Midday (11:00-13:00)` |
| `3` | `Afternoon (14:00-16:00)` |

### Room Rules per Building

- **Academic Blocks (`AB1`, `AB2`, `Physics`, `AB3`, `Math`):** **10 rooms each** (50 rooms total), numbered `i = 1..10`:
  - **Room ID:** `buildingIndex * 100 + i` (`101`–`110`, `201`–`210`, `301`–`310`, `501`–`510`, `601`–`610`)
  - **Capacity:** `25` for rooms `01`–`04`, `50` for rooms `05`–`08`, `120` for rooms `09`–`10`
  - **Projector:** `Yes` for all rooms except `#03` (`No`)
  - **Whiteboard:** `Yes` for all rooms except `#10` (`No`)
  - **Initial Timetable:** Deterministic formula so rooms have a realistic mix of `VACANT` and `FULL (class)` slots:
    - Morning (`slots[0]`): `FULL (class)` when `(building + i) % 2 == 0`
    - Midday (`slots[1]`): `FULL (class)` when `(i + 1) % 3 == 0`
    - Afternoon (`slots[2]`): `FULL (class)` when `i % 4 == 0`
- **Junaid Zaidi Library (`4`):** **3 studio rooms** (`401` `LIB-Studio1`, `402` `LIB-Studio2`, `403` `LIB-Studio3`), capacity `8`, **Projector:** `No`, **Whiteboard:** `Yes`.
  - `401`: Morning `FULL`, Midday `VACANT`, Afternoon `VACANT`
  - `402`: Morning `VACANT`, Midday `FULL`, Afternoon `VACANT`
  - `403`: Morning `VACANT`, Midday `VACANT`, Afternoon `FULL`
- **Main Gate (`0`):** `0` rooms (entry landmark only).

---

## Data Structures & Algorithms (CSC211 Lab Mapping)

| # | Data Structure / Algorithm | Lab Manual Ref. | Purpose in Project | Time Complexity | Space Complexity |
| :-: | :--- | :---: | :--- | :---: | :---: |
| 1 | **Graph (Adjacency Matrix)** | Lab 11 | Stores 7 campus locations & 10 undirected weighted edges loaded from `campus_map.txt` | Edge lookup $O(1)$, Load $O(V^2 + E)$ | $O(V^2)$ |
| 2 | **Dijkstra's Algorithm** | Lab 11 | Computes shortest walking distance & path from user's location to all buildings | $O(V^2)$ (matrix scan) | $O(V)$ |
| 3 | **Min Heap (Priority Queue)** | Lab 10 | Array `H[]` keeping the nearest matching room at index `0` | Insert $O(\log n)$, Extract-Min $O(\log n)$ | $O(n)$ |
| 4 | **Hash Table (Separate Chaining)** | Lab 13 (Act. 6) | Fast Room ID lookup using `key = roomId % 10` (`hashTable[10]`) | Avg $O(1)$, Worst $O(n)$ | $O(n)$ |
| 5 | **Binary Search Tree (BST)** | Lab 07 | Indexes rooms by `capacity` for sorted range search with left-branch pruning | Avg $O(\log n + k)$, Worst $O(n)$ | $O(n)$ |
| 6 | **Singly Linked List** | Lab 02 | Stores active student reservations (`resFirst`, `resLast`) | Insert $O(1)$, Delete/Display $O(r)$ | $O(r)$ |
| 7 | **FIFO Linked Queue** | Lab 06 | Global waiting list (`qFront`, `qRear`) for auto-assigning cancelled rooms | Enqueue $O(1)$, Dequeue-match $O(w)$ | $O(w)$ |

*(Here $V = 7$ nodes, $E = 10$ edges, $n = 53$ rooms, $k$ = matched BST results, $r$ = active reservations, $w$ = waiting students.)*

---

## Complete Function Reference (`main.cpp`)

| Section | Function | Purpose |
| :--- | :--- | :--- |
| **Helpers** | `statusText(s)` | Maps `0`/`1`/`2` to `"VACANT"`, `"FULL (class)"`, or `"RESERVED"`. |
| **Helpers** | `pad(text, width)` | Right-pads strings with spaces so CLI table columns align cleanly. |
| **Graph & Dijkstra** | `loadCampusMap(filename)` | Zeroes `adjMatrix`, loads `u v d` edges symmetrically from `campus_map.txt`. |
| **Graph & Dijkstra** | `findMinDist(dist, visited)` | Returns the unvisited node with minimum distance. |
| **Graph & Dijkstra** | `runDijkstra(start, dist, parent)` | Computes shortest distances and `parent[]` paths from `start`. |
| **Graph & Dijkstra** | `printPath(start, end, parent)` | Backtracks `parent[]` to print the path from `start` to `end`. |
| **Hash Table** | `initHash()` | Sets all 10 hash buckets to `NULL`. |
| **Hash Table** | `insertHash(roomId, roomIndex)` | Inserts into bucket `roomId % 10` using separate chaining. |
| **Hash Table** | `searchHash(roomId)` | Returns `roomIndex` in bucket `roomId % 10`, or `-1`. |
| **BST** | `insertBST(root, roomIndex)` | Recursively inserts room ordered by `capacity`. |
| **BST** | `searchBST(root, minCap, slot, count)` | In-order traversal displaying rooms with `capacity >= minCap`. |
| **Room Loader** | `addRoom(...)` | Saves room to `rooms[]`, Hash Table, and BST. |
| **Room Loader** | `loadRooms()` | Generates all 53 sample rooms (50 across 5 academic blocks + 3 Library studios). |
| **Min Heap** | `parentIdx`, `leftChild`, `rightChild` | Binary heap index formulas. |
| **Min Heap** | `shiftUp(i)` / `shiftDown(i)` | Restores min-heap distance ordering. |
| **Min Heap** | `insertHeap(roomIndex, dist)` | Inserts room and bubbles up by distance. |
| **Min Heap** | `extractMin()` | Removes and returns the closest room (`H[0]`). |
| **Linked List** | `insertReservation(...)` | Appends a new reservation node with auto-incremented `resId`. |
| **Linked List** | `removeReservation(...)` | Unlinks and deletes a reservation by `resId`. |
| **Linked List** | `displayReservations()` | Prints all active bookings in an aligned table. |
| **FIFO Queue** | `enqueue(...)` | Adds a waiting student (with `regNo`) at `qRear`. |
| **FIFO Queue** | `dequeueForRoom(...)` | Removes the first waiting student matching `(roomIndex, slot)`. |
| **FIFO Queue** | `displayQueue()` | Prints the full waiting list from `qFront` to `NULL`. |
| **CLI Workflow** | `showLocations()` / `showSlots()` | Prints numbered locations (`0`–`6`) and slots (`1`–`3`). |
| **CLI Workflow** | `readName()` / `readRegNo()` | Safely reads full-line student name and registration number. |
| **CLI Workflow** | `reserveRoom(idx, slot, groupSize)` | Re-checks availability (prevents double booking) and books room. |
| **CLI Workflow** | `findNextVacantSlot(idx, currentSlot)` | Finds the next vacant slot after `currentSlot` in the same room. |
| **CLI Workflow** | `handleFullRoomOption(...)` | Prompts: next slot, next nearest room (if applicable), or waitlist. |
| **Menu Options** | `optionFindNearest()` | Menu `1`: Dijkstra + Min Heap search, direct booking or full-room branch. |
| **Menu Options** | `optionSearchRooms()` | Menu `2`: Hash Table ID lookup or BST capacity search. |
| **Menu Options** | `optionManageReservations()` | Menu `3`: View/cancel reservations + automatic waitlist allocation. |
| **Menu Options** | `optionViewBuildingRooms()` | Menu `4`: Aligned room table for a chosen building + waiting list. |
| **Cleanup & Main** | `freeBST(root)` / `cleanup()` / `main()` | Frees all dynamic memory on exit; runs the 4-option menu loop. |

---

## Project Files

```text
CUI-Smart-Study-Space-Finder/
├── main.cpp           # Complete procedural C++ CLI application (all 7 DSAs)
├── campus_map.txt     # Weighted undirected campus graph (7 nodes, 10 edges)
├── .gitignore         # Ignores compiled binaries and editor files
└── README.md          # Project documentation and viva guide
```

---

## How to Compile & Run

### Using `g++` (Windows / Linux / macOS)
Make sure `campus_map.txt` is in the **same folder** as the executable:

```bash
g++ -std=c++17 -Wall -Wextra main.cpp -o cui_room_finder
./cui_room_finder
```

On Windows PowerShell:

```powershell
g++ -std=c++17 -Wall -Wextra main.cpp -o cui_room_finder.exe
.\cui_room_finder.exe
```

### Using Dev-C++
1. Place `main.cpp` and `campus_map.txt` in the same folder.
2. Open `main.cpp` in Dev-C++.
3. Press **`F11`** to compile and run.

---

## Verified Sample Demo Walkthrough

```text
==============================================================
  CUI Smart Study Space Finder & Automatic Room Allocation
  CSC211 DSA Project | 53 sample rooms loaded
==============================================================

--- MENU ---
1. Find & Reserve Nearest Room (Dijkstra + Min Heap)
2. Search Rooms (Hash Table / BST)
3. View & Cancel Reservations (Linked List + Queue)
4. View Rooms by Building & Waiting List
0. Exit
Choice: 1
...
Nearest matching room: AB1-09 (ID: 109, AB1 (Engineering), Cap: 120)
Distance: 130 m | Path: Main Gate -> AB1 (Engineering)
Status: FULL (class)

Room is FULL for Morning (08:30-10:30). Choose an option:
  1. Reserve NEXT available slot in AB1-09
  2. Find NEXT NEAREST available room
  3. Join waiting list (Queue)
  0. Cancel
Choice: 1
Next free slot: Midday (11:00-13:00). Reserve it? (y/n): y
Enter student name: Ali Hassan
Enter Reg No. (e.g. SP25-BED-090): SP25-BED-090

RESERVED! Res ID: 1 | AB1-09 (AB1 (Engineering)) | Midday (11:00-13:00) | Ali Hassan (SP25-BED-090)
```

When another student requests **`AB1-09` (Midday)**, it shows `Status: RESERVED` and lets them either pick the next slot, find the next nearest room (**`AB2-09`**, 190 m via `Main Gate -> AB1 -> AB2`), or join the FIFO queue. When **Reservation `#1`** is cancelled in Option 3:

```text
Cancelled reservation #1 (Ali Hassan, AB1-09, Midday (11:00-13:00)).
AUTO-ASSIGNED from waiting list to Adan Haider (SP25-BED-118, New Res ID: 2)!
```

Aligned building room output (Option 4 → `3` Physics Block):

```text
--- Physics Block Rooms [SAMPLE DATA] ---
ID    Code          Cap   Proj   WB    Morning        Midday         Afternoon
----------------------------------------------------------------------------------
301   PHY-01        25    Yes    Yes   FULL (class)   VACANT         VACANT
302   PHY-02        25    Yes    Yes   VACANT         FULL (class)   VACANT
303   PHY-03        25    No     Yes   FULL (class)   VACANT         VACANT
304   PHY-04        25    Yes    Yes   VACANT         VACANT         FULL (class)
305   PHY-05        50    Yes    Yes   FULL (class)   FULL (class)   VACANT
306   PHY-06        50    Yes    Yes   VACANT         VACANT         VACANT
307   PHY-07        50    Yes    Yes   FULL (class)   VACANT         VACANT
308   PHY-08        50    Yes    Yes   VACANT         FULL (class)   FULL (class)
309   PHY-09        120   Yes    Yes   FULL (class)   VACANT         VACANT
310   PHY-10        120   Yes    No    VACANT         VACANT         VACANT
```

---

## Viva Preparation Split

- **Member 1 (Syed Hassan Raza — Navigation & Prioritization):** Graph (`adjMatrix`), `loadCampusMap`, Dijkstra's algorithm (`runDijkstra`, `printPath`), and Min Heap (`shiftUp`, `shiftDown`, `insertHeap`, `extractMin`).
- **Member 2 (Syed Adan Haider — Room Lookup & Booking Management):** Hash Table (`roomId % 10` chaining), Capacity BST (`insertBST`, `searchBST`), Reservation Singly Linked List (`insertReservation`, `removeReservation`), and FIFO Waiting Queue (`enqueue`, `dequeueForRoom`).
