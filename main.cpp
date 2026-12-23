/*
 * CUI Smart Study Space Finder & Automatic Room Allocation System
 * CSC211 - Data Structures & Algorithms (Simple Procedural C++ - NO OOP)
 *
 * Manual DSA implementations (matching CSC211 Lab Manual):
 *   - Lab 02: Singly Linked List        -> Active reservations
 *   - Lab 06: FIFO Linked Queue         -> Waiting list
 *   - Lab 07: Binary Search Tree (BST)  -> Search rooms by capacity
 *   - Lab 10: Min Heap / Priority Queue -> Nearest room first
 *   - Lab 11: Graph (Adjacency Matrix)  -> Campus map & Dijkstra shortest path
 *   - Lab 13: Hash Table (Chaining)     -> Search room by ID (id % 10)
 */

#include <iostream>
#include <fstream>
#include <string>

using namespace std;

// ---------------- CONSTANTS & LABELS ----------------
const int NUM_NODES = 7;
const int MAX_ROOMS = 60;
const int NUM_SLOTS = 3;
const int HASH_SIZE = 10;
const int INF       = 999999;

const int SLOT_VACANT   = 0;
const int SLOT_CLASS    = 1;
const int SLOT_RESERVED = 2;

string placeName[NUM_NODES] = {
    "Main Gate",
    "AB1 (Engineering)",
    "AB2 (Computer Science)",
    "Physics Block",
    "Junaid Zaidi Library",
    "AB3 (Biosciences)",
    "Mathematics Block"
};

string slotName[NUM_SLOTS] = {
    "Morning (08:30-10:30)",
    "Midday (11:00-13:00)",
    "Afternoon (14:00-16:00)"
};

string statusText(int s) {
    if (s == SLOT_VACANT) return "VACANT";
    if (s == SLOT_CLASS)  return "FULL (class)";
    return "RESERVED";
}

string pad(string text, int width) {
    while ((int)text.length() < width) text += " ";
    return text;
}

// ---------------- 1. GRAPH & DIJKSTRA (Lab 11) ----------------
int adjMatrix[NUM_NODES][NUM_NODES];

bool loadCampusMap(string filename) {
    for (int i = 0; i < NUM_NODES; i++)
        for (int j = 0; j < NUM_NODES; j++)
            adjMatrix[i][j] = 0;

    ifstream file(filename);
    if (!file.is_open()) {
        cout << "ERROR: Could not open " << filename << "\n";
        return false;
    }

    int u, v, d;
    while (file >> u >> v >> d) {
        if (u >= 0 && u < NUM_NODES && v >= 0 && v < NUM_NODES && d > 0) {
            adjMatrix[u][v] = d;
            adjMatrix[v][u] = d; // undirected graph
        }
    }
    file.close();
    return true;
}

int findMinDist(int dist[], bool visited[]) {
    int minVal = INF, minIdx = -1;
    for (int i = 0; i < NUM_NODES; i++) {
        if (!visited[i] && dist[i] < minVal) {
            minVal = dist[i];
            minIdx = i;
        }
    }
    return minIdx;
}

void runDijkstra(int start, int dist[], int parent[]) {
    bool visited[NUM_NODES];
    for (int i = 0; i < NUM_NODES; i++) {
        dist[i] = INF;
        parent[i] = -1;
        visited[i] = false;
    }
    dist[start] = 0;

    for (int count = 0; count < NUM_NODES; count++) {
        int u = findMinDist(dist, visited);
        if (u == -1) break;
        visited[u] = true;

        for (int v = 0; v < NUM_NODES; v++) {
            if (!visited[v] && adjMatrix[u][v] > 0) {
                if (dist[u] + adjMatrix[u][v] < dist[v]) {
                    dist[v] = dist[u] + adjMatrix[u][v];
                    parent[v] = u;
                }
            }
        }
    }
}

void printPath(int start, int end, int parent[]) {
    int path[NUM_NODES];
    int len = 0;
    for (int c = end; c != -1 && len < NUM_NODES; c = parent[c]) {
        path[len++] = c;
        if (c == start) break;
    }
    for (int i = len - 1; i >= 0; i--) {
        cout << placeName[path[i]];
        if (i > 0) cout << " -> ";
    }
}

// ---------------- 2. ROOMS, HASH TABLE (Lab 13) & BST (Lab 07) ----------------
struct Room {
    int id;
    string code;
    int building;          // node index 1..6 (0 = Main Gate has no rooms)
    int capacity;
    bool hasProjector;
    bool hasWhiteboard;
    int slots[NUM_SLOTS];  // 0 = VACANT, 1 = CLASS, 2 = RESERVED
};

Room rooms[MAX_ROOMS];

int roomCount = 0;

// Hash Table (Separate Chaining, key = roomId % 10)
struct HashNode {
    int roomIndex;
    HashNode* next;
};
HashNode* hashTable[HASH_SIZE];

void initHash() {
    for (int i = 0; i < HASH_SIZE; i++) hashTable[i] = NULL;
}

void insertHash(int roomId, int roomIndex) {
    int key = roomId % HASH_SIZE;
    HashNode* n = new HashNode;
    n->roomIndex = roomIndex;
    n->next = NULL;

    if (hashTable[key] == NULL) {
        hashTable[key] = n;
    } else {
        HashNode* t = hashTable[key];
        while (t->next != NULL) t = t->next;
        t->next = n;
    }
}

int searchHash(int roomId) {
    int key = roomId % HASH_SIZE;
    HashNode* t = hashTable[key];
    while (t != NULL) {
        if (rooms[t->roomIndex].id == roomId) return t->roomIndex;
        t = t->next;
    }
    return -1;
}

// Binary Search Tree (ordered by seating capacity)
struct BSTNode {
    int roomIndex;
    int capacity;
    BSTNode* left;
    BSTNode* right;
};
BSTNode* bstRoot = NULL;

BSTNode* insertBST(BSTNode* root, int roomIndex) {
    if (root == NULL) {
        BSTNode* n = new BSTNode;
        n->roomIndex = roomIndex;
        n->capacity = rooms[roomIndex].capacity;
        n->left = n->right = NULL;
        return n;
    }
    if (rooms[roomIndex].capacity < root->capacity)
        root->left = insertBST(root->left, roomIndex);
    else
        root->right = insertBST(root->right, roomIndex);
    return root;
}

void searchBST(BSTNode* root, int minCap, int slot, int& count) {
    if (root == NULL) return;
    if (root->capacity >= minCap) searchBST(root->left, minCap, slot, count);

    if (root->capacity >= minCap) {
        Room& r = rooms[root->roomIndex];
        cout << pad(to_string(r.id), 6)
             << pad(r.code, 14)
             << pad(placeName[r.building], 25)
             << pad(to_string(r.capacity), 6)
             << statusText(r.slots[slot]) << "\n";
        count++;
    }
    searchBST(root->right, minCap, slot, count);
}

void addRoom(int id, string code, int bld, int cap, bool proj, bool wb,
             int s0, int s1, int s2) {
    Room& r = rooms[roomCount];
    r.id = id;
    r.code = code;
    r.building = bld;
    r.capacity = cap;
    r.hasProjector = proj;
    r.hasWhiteboard = wb;
    r.slots[0] = s0; r.slots[1] = s1; r.slots[2] = s2;

    insertHash(id, roomCount);
    bstRoot = insertBST(bstRoot, roomCount);
    roomCount++;
}

void loadRooms() {
    int bldIds[5] = { 1, 2, 3, 5, 6 };
    string prefixes[5] = { "AB1-", "AB2-", "PHY-", "AB3-", "MATH-" };

    // 10 sample rooms in each of AB1, AB2, Physics, AB3, Math (50 rooms)
    for (int k = 0; k < 5; k++) {
        int b = bldIds[k];
        for (int i = 1; i <= 10; i++) {
            int id = b * 100 + i;
            string num = (i < 10 ? "0" : "") + to_string(i);
            int cap = (i <= 4) ? 25 : ((i <= 8) ? 50 : 120);
            bool proj = (i != 3);
            bool wb = (i != 10);
            int s0 = ((b + i) % 2 == 0) ? SLOT_CLASS : SLOT_VACANT;
            int s1 = ((i + 1) % 3 == 0) ? SLOT_CLASS : SLOT_VACANT;
            int s2 = (i % 4 == 0) ? SLOT_CLASS : SLOT_VACANT;
            addRoom(id, prefixes[k] + num, b, cap, proj, wb, s0, s1, s2);
        }
    }

    // 3 studio rooms in Junaid Zaidi Library (node 4) -> 53 rooms total
    addRoom(401, "LIB-Studio1", 4, 8, false, true, SLOT_CLASS,  SLOT_VACANT, SLOT_VACANT);
    addRoom(402, "LIB-Studio2", 4, 8, false, true, SLOT_VACANT, SLOT_CLASS,  SLOT_VACANT);
    addRoom(403, "LIB-Studio3", 4, 8, false, true, SLOT_VACANT, SLOT_VACANT, SLOT_CLASS);
}

// ---------------- 3. MIN HEAP / PRIORITY QUEUE (Lab 10) ----------------
struct HeapItem {
    int roomIndex;
    int dist;
};
HeapItem H[MAX_ROOMS];
int heapSize = -1;

int parentIdx(int i)  { return (i - 1) / 2; }
int leftChild(int i)  { return 2 * i + 1; }
int rightChild(int i) { return 2 * i + 2; }

void shiftUp(int i) {
    while (i > 0 && H[parentIdx(i)].dist > H[i].dist) {
        HeapItem t = H[parentIdx(i)];
        H[parentIdx(i)] = H[i];
        H[i] = t;
        i = parentIdx(i);
    }
}

void shiftDown(int i) {
    int minIdx = i;
    int l = leftChild(i), r = rightChild(i);
    if (l <= heapSize && H[l].dist < H[minIdx].dist) minIdx = l;
    if (r <= heapSize && H[r].dist < H[minIdx].dist) minIdx = r;
    if (minIdx != i) {
        HeapItem t = H[i];
        H[i] = H[minIdx];
        H[minIdx] = t;
        shiftDown(minIdx);
    }
}

void insertHeap(int roomIndex, int dist) {
    heapSize++;
    H[heapSize].roomIndex = roomIndex;
    H[heapSize].dist = dist;
    shiftUp(heapSize);
}

HeapItem extractMin() {
    HeapItem top = H[0];
    H[0] = H[heapSize--];
    if (heapSize >= 0) shiftDown(0);
    return top;
}

// ---------------- 4. SINGLY LINKED LIST - RESERVATIONS (Lab 02) ----------------
struct ReservationNode {
    int resId;
    string studentName;
    string regNo;
    int roomIndex;
    int slot;
    int groupSize;
    ReservationNode* next;
};
ReservationNode* resFirst = NULL;
ReservationNode* resLast  = NULL;
int nextResId = 1;

ReservationNode* insertReservation(string name, string regNo, int roomIdx, int slot, int groupSize) {
    ReservationNode* p = new ReservationNode;
    p->resId = nextResId++;
    p->studentName = name;
    p->regNo = regNo;
    p->roomIndex = roomIdx;
    p->slot = slot;
    p->groupSize = groupSize;
    p->next = NULL;

    if (resFirst == NULL) resFirst = resLast = p;
    else { resLast->next = p; resLast = p; }
    return p;
}

bool removeReservation(int resId, int& outRoomIdx, int& outSlot, string& outName) {
    ReservationNode* q = resFirst;
    ReservationNode* prev = NULL;
    while (q != NULL && q->resId != resId) { prev = q; q = q->next; }
    if (q == NULL) return false;

    outRoomIdx = q->roomIndex;
    outSlot = q->slot;
    outName = q->studentName;

    if (q == resFirst && q == resLast) resFirst = resLast = NULL;
    else if (q == resFirst) resFirst = resFirst->next;
    else if (q == resLast)  { prev->next = NULL; resLast = prev; }
    else prev->next = q->next;

    delete q;
    return true;
}

void displayReservations() {
    if (resFirst == NULL) {
        cout << "No active reservations.\n";
        return;
    }
    cout << pad("ResID", 7) << pad("Room", 14) << pad("Slot", 25)
         << pad("Student", 18) << pad("Reg No.", 16) << "Group\n";
    cout << string(86, '-') << "\n";
    for (ReservationNode* p = resFirst; p != NULL; p = p->next) {
        cout << pad(to_string(p->resId), 7)
             << pad(rooms[p->roomIndex].code, 14)
             << pad(slotName[p->slot], 25)
             << pad(p->studentName, 18)
             << pad(p->regNo, 16)
             << p->groupSize << "\n";
    }
}

// ---------------- 5. GLOBAL FIFO QUEUE - WAITING LIST (Lab 06) ----------------
struct WaitNode {
    string studentName;
    string regNo;
    int roomIndex;
    int slot;
    int groupSize;
    WaitNode* next;
};
WaitNode* qFront = NULL;
WaitNode* qRear  = NULL;

void enqueue(string name, string regNo, int roomIdx, int slot, int groupSize) {
    WaitNode* n = new WaitNode;
    n->studentName = name;
    n->regNo = regNo;
    n->roomIndex = roomIdx;
    n->slot = slot;
    n->groupSize = groupSize;
    n->next = NULL;

    if (qRear == NULL) qFront = qRear = n;
    else { qRear->next = n; qRear = n; }
}

bool dequeueForRoom(int roomIdx, int slot, string& outName, string& outReg, int& outGroup) {
    WaitNode* curr = qFront;
    WaitNode* prev = NULL;
    while (curr != NULL) {
        if (curr->roomIndex == roomIdx && curr->slot == slot) {
            outName = curr->studentName;
            outReg = curr->regNo;
            outGroup = curr->groupSize;
            if (curr == qFront && curr == qRear) qFront = qRear = NULL;
            else if (curr == qFront) qFront = qFront->next;
            else if (curr == qRear)  { prev->next = NULL; qRear = prev; }
            else prev->next = curr->next;
            delete curr;
            return true;
        }
        prev = curr;
        curr = curr->next;
    }
    return false;
}

void displayQueue() {
    cout << "\n--- Waiting List (FIFO Queue) ---\n";
    if (qFront == NULL) {
        cout << "Waiting list is empty.\n";
        return;
    }
    int pos = 1;
    for (WaitNode* w = qFront; w != NULL; w = w->next) {
        cout << pos++ << ". " << w->studentName << " (" << w->regNo << ") -> "
             << rooms[w->roomIndex].code
             << " (" << slotName[w->slot] << ", group " << w->groupSize << ")\n";
    }
}

// ---------------- 6. HELPER & MENU FUNCTIONS ----------------
void showLocations() {
    for (int i = 0; i < NUM_NODES; i++)
        cout << "  " << i << ". " << placeName[i] << "\n";
}

void showSlots() {
    for (int s = 0; s < NUM_SLOTS; s++)
        cout << "  " << (s + 1) << ". " << slotName[s] << "\n";
}

string readName() {
    string name;
    cout << "Enter student name: ";
    cin.ignore(1000, '\n');
    getline(cin, name);
    return name.empty() ? "Student" : name;
}

string readRegNo() {
    string reg;
    cout << "Enter Reg No. (e.g. SP25-BED-090): ";
    getline(cin, reg);
    return reg.empty() ? "N/A" : reg;
}

void reserveRoom(int idx, int slot, int groupSize) {
    // Re-check availability right before booking (prevents double booking)
    if (rooms[idx].slots[slot] != SLOT_VACANT) {
        cout << "Sorry, " << rooms[idx].code << " is already "
             << statusText(rooms[idx].slots[slot]) << ".\n";
        return;
    }
    string name = readName();
    string regNo = readRegNo();
    rooms[idx].slots[slot] = SLOT_RESERVED;
    ReservationNode* r = insertReservation(name, regNo, idx, slot, groupSize);
    cout << "\nRESERVED! Res ID: " << r->resId << " | " << rooms[idx].code
         << " (" << placeName[rooms[idx].building] << ") | " << slotName[slot]
         << " | " << name << " (" << regNo << ")\n";
}

int findNextVacantSlot(int idx, int currentSlot) {
    for (int s = currentSlot + 1; s < NUM_SLOTS; s++) {
        if (rooms[idx].slots[s] == SLOT_VACANT) return s;
    }
    return -1;
}

void handleFullRoomOption(int idx, int slot, int groupSize, bool allowNextRoom,
                          int start, int dist[], int parent[]) {
    cout << "\nRoom is FULL for " << slotName[slot] << ". Choose an option:\n";
    cout << "  1. Reserve NEXT available slot in " << rooms[idx].code << "\n";
    if (allowNextRoom) cout << "  2. Find NEXT NEAREST available room\n";
    cout << "  3. Join waiting list (Queue)\n";
    cout << "  0. Cancel\n";
    cout << "Choice: ";
    int opt;
    cin >> opt;

    if (opt == 1) {
        int nextSlot = findNextVacantSlot(idx, slot);
        if (nextSlot == -1) {
            cout << "No later free slots today in " << rooms[idx].code << ".\n";
        } else {
            cout << "Next free slot: " << slotName[nextSlot] << ". Reserve it? (y/n): ";
            char ans;
            cin >> ans;
            if (ans == 'y' || ans == 'Y') reserveRoom(idx, nextSlot, groupSize);
        }
    } else if (opt == 2 && allowNextRoom) {
        while (heapSize >= 0) {
            HeapItem next = extractMin();
            if (rooms[next.roomIndex].slots[slot] == SLOT_VACANT) {
                int nIdx = next.roomIndex;
                cout << "\nNext nearest FREE room: " << rooms[nIdx].code
                     << " (ID: " << rooms[nIdx].id << ", " << placeName[rooms[nIdx].building]
                     << ", Cap: " << rooms[nIdx].capacity << ")\n";
                cout << "Distance: " << dist[rooms[nIdx].building] << " m | Path: ";
                printPath(start, rooms[nIdx].building, parent);
                cout << "\nReserve this room? (y/n): ";
                char ans;
                cin >> ans;
                if (ans == 'y' || ans == 'Y') reserveRoom(nIdx, slot, groupSize);
                return;
            }
        }
        cout << "No other matching rooms are free for " << slotName[slot] << ".\n";
    } else if (opt == 3) {
        string name = readName();
        string regNo = readRegNo();
        enqueue(name, regNo, idx, slot, groupSize);
        cout << name << " (" << regNo << ") added to waiting list for "
             << rooms[idx].code << " (" << slotName[slot] << ").\n";
    }
}

void optionFindNearest() {
    int start, slot, groupSize;
    char projAns, wbAns;

    cout << "\nSelect your current location:\n";
    showLocations();
    cout << "Enter location (0-" << (NUM_NODES - 1) << "): ";
    cin >> start;
    if (start < 0 || start >= NUM_NODES) { cout << "Invalid location.\n"; return; }

    cout << "\nSelect time slot [SAMPLE DATA]:\n";
    showSlots();
    cout << "Enter slot (1-3): ";
    cin >> slot;
    slot--;
    if (slot < 0 || slot >= NUM_SLOTS) { cout << "Invalid slot.\n"; return; }

    cout << "Enter group size (1-120): ";
    cin >> groupSize;
    cout << "Need projector? (y/n): ";
    cin >> projAns;
    cout << "Need whiteboard? (y/n): ";
    cin >> wbAns;
    bool needProj = (projAns == 'y' || projAns == 'Y');
    bool needWb   = (wbAns == 'y' || wbAns == 'Y');

    int dist[NUM_NODES], parent[NUM_NODES];
    runDijkstra(start, dist, parent);

    heapSize = -1;
    for (int i = 0; i < roomCount; i++) {
        if (rooms[i].capacity < groupSize) continue;
        if (needProj && !rooms[i].hasProjector) continue;
        if (needWb && !rooms[i].hasWhiteboard) continue;
        insertHeap(i, dist[rooms[i].building]);
    }

    if (heapSize < 0) {
        cout << "No rooms match your requirements.\n";
        return;
    }

    HeapItem top = extractMin();
    int idx = top.roomIndex;
    cout << "\nNearest matching room: " << rooms[idx].code
         << " (ID: " << rooms[idx].id << ", " << placeName[rooms[idx].building]
         << ", Cap: " << rooms[idx].capacity << ")\n";
    cout << "Distance: " << top.dist << " m | Path: ";
    printPath(start, rooms[idx].building, parent);
    cout << "\nStatus: " << statusText(rooms[idx].slots[slot]) << "\n";

    if (rooms[idx].slots[slot] == SLOT_VACANT) {
        cout << "Reserve this room? (y/n): ";
        char ans;
        cin >> ans;
        if (ans == 'y' || ans == 'Y') reserveRoom(idx, slot, groupSize);
    } else {
        handleFullRoomOption(idx, slot, groupSize, true, start, dist, parent);
    }
}

void optionSearchRooms() {
    cout << "\n1. Search by Room ID (Hash Table, id % 10)\n";
    cout << "2. Search by Minimum Capacity (BST)\n";
    cout << "Choice: ";
    int sub;
    cin >> sub;

    if (sub == 1) {
        int id;
        cout << "Enter Room ID (e.g. 101-110, 201-210, 301-310, 401-403, 501-510, 601-610): ";
        cin >> id;
        int idx = searchHash(id);
        if (idx == -1) { cout << "Room ID not found.\n"; return; }

        Room& r = rooms[idx];
        cout << "\nFound in hash bucket [" << (id % HASH_SIZE) << "]: " << r.code
             << " | " << placeName[r.building] << " | Cap: " << r.capacity
             << " | Proj: " << (r.hasProjector ? "Yes" : "No")
             << " | Whiteboard: " << (r.hasWhiteboard ? "Yes" : "No") << "\n";
        for (int s = 0; s < NUM_SLOTS; s++)
            cout << "  " << (s + 1) << ". " << slotName[s] << " -> " << statusText(r.slots[s]) << "\n";

        cout << "Pick slot to reserve/waitlist (1-3, or 0 to return): ";
        int sc;
        cin >> sc;
        if (sc >= 1 && sc <= NUM_SLOTS) {
            int slot = sc - 1;
            if (r.slots[slot] == SLOT_VACANT) {
                reserveRoom(idx, slot, r.capacity);
            } else {
                int dummyD[NUM_NODES] = {0}, dummyP[NUM_NODES] = {0};
                handleFullRoomOption(idx, slot, r.capacity, false, 0, dummyD, dummyP);
            }
        }
    } else if (sub == 2) {
        int minCap, slot;
        cout << "Enter minimum capacity: ";
        cin >> minCap;
        showSlots();
        cout << "Enter slot (1-3): ";
        cin >> slot;
        slot--;
        if (slot < 0 || slot >= NUM_SLOTS) { cout << "Invalid slot.\n"; return; }

        cout << "\n" << pad("ID", 6) << pad("Code", 14) << pad("Building", 25)
             << pad("Cap", 6) << "Status\n";
        cout << string(65, '-') << "\n";
        int count = 0;
        searchBST(bstRoot, minCap, slot, count);
        if (count == 0) cout << "No rooms found with capacity >= " << minCap << ".\n";
    }
}

void optionManageReservations() {
    cout << "\n--- Active Reservations (Linked List) ---\n";
    displayReservations();
    if (resFirst == NULL) return;

    cout << "\nEnter Reservation ID to cancel (0 to go back): ";
    int id;
    cin >> id;
    if (id == 0) return;

    int roomIdx, slot;
    string oldName;
    if (!removeReservation(id, roomIdx, slot, oldName)) {
        cout << "Reservation ID not found.\n";
        return;
    }
    cout << "Cancelled reservation #" << id << " (" << oldName << ", "
         << rooms[roomIdx].code << ", " << slotName[slot] << ").\n";

    string nextName, nextReg;
    int nextGroup;
    if (dequeueForRoom(roomIdx, slot, nextName, nextReg, nextGroup)) {
        rooms[roomIdx].slots[slot] = SLOT_RESERVED;
        ReservationNode* autoRes = insertReservation(nextName, nextReg, roomIdx, slot, nextGroup);
        cout << "AUTO-ASSIGNED from waiting list to " << nextName
             << " (" << nextReg << ", New Res ID: " << autoRes->resId << ")!\n";
    } else {
        rooms[roomIdx].slots[slot] = SLOT_VACANT;
        cout << rooms[roomIdx].code << " is now VACANT for " << slotName[slot] << ".\n";
    }
}

void optionViewBuildingRooms() {
    cout << "\nSelect building:\n";
    for (int i = 1; i < NUM_NODES; i++)
        cout << "  " << i << ". " << placeName[i] << "\n";
    cout << "Enter building (1-6): ";
    int b;
    cin >> b;
    if (b < 1 || b >= NUM_NODES) { cout << "Invalid building.\n"; return; }

    cout << "\n--- " << placeName[b] << " Rooms [SAMPLE DATA] ---\n";
    cout << pad("ID", 6) << pad("Code", 14) << pad("Cap", 6)
         << pad("Proj", 7) << pad("WB", 6)
         << pad("Morning", 15) << pad("Midday", 15) << "Afternoon\n";
    cout << string(82, '-') << "\n";
    for (int i = 0; i < roomCount; i++) {
        if (rooms[i].building == b) {
            Room& r = rooms[i];
            cout << pad(to_string(r.id), 6)
                 << pad(r.code, 14)
                 << pad(to_string(r.capacity), 6)
                 << pad(r.hasProjector ? "Yes" : "No", 7)
                 << pad(r.hasWhiteboard ? "Yes" : "No", 6)
                 << pad(statusText(r.slots[0]), 15)
                 << pad(statusText(r.slots[1]), 15)
                 << statusText(r.slots[2]) << "\n";
        }
    }
    displayQueue();
}

void freeBST(BSTNode* root) {
    if (root == NULL) return;
    freeBST(root->left);
    freeBST(root->right);
    delete root;
}

void cleanup() {
    for (int i = 0; i < HASH_SIZE; i++) {
        HashNode* c = hashTable[i];
        while (c != NULL) { HashNode* n = c->next; delete c; c = n; }
    }
    while (resFirst != NULL) {
        ReservationNode* n = resFirst->next; delete resFirst; resFirst = n;
    }
    while (qFront != NULL) {
        WaitNode* n = qFront->next; delete qFront; qFront = n;
    }
    freeBST(bstRoot);
}

// ---------------- MAIN ----------------
int main() {
    initHash();
    if (!loadCampusMap("campus_map.txt")) return 1;
    loadRooms();

    cout << "==============================================================\n";
    cout << "  CUI Smart Study Space Finder & Automatic Room Allocation\n";
    cout << "  CSC211 DSA Project | " << roomCount << " sample rooms loaded\n";
    cout << "==============================================================\n";

    int choice = -1;
    do {
        cout << "\n--- MENU ---\n";
        cout << "1. Find & Reserve Nearest Room (Dijkstra + Min Heap)\n";
        cout << "2. Search Rooms (Hash Table / BST)\n";
        cout << "3. View & Cancel Reservations (Linked List + Queue)\n";
        cout << "4. View Rooms by Building & Waiting List\n";
        cout << "0. Exit\n";
        cout << "Choice: ";
        if (!(cin >> choice)) break;

        switch (choice) {
            case 1: optionFindNearest();        break;
            case 2: optionSearchRooms();        break;
            case 3: optionManageReservations(); break;
            case 4: optionViewBuildingRooms();  break;
            case 0: cout << "Goodbye!\n";       break;
            default: cout << "Invalid choice.\n";
        }
    } while (choice != 0);

    cleanup();
    return 0;
}
