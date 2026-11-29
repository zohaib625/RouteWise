#include <iostream> 
#include <fstream> 
#include <string>   

using namespace std;

void printColumn(string text, int width) {
    cout << text; // Pehle asal text print karein
    int spacesNeeded = width - (int)text.length(); // Dekhein kitni khali spaces baqi hain
    if (spacesNeeded > 0) {
        for (int i = 0; i < spacesNeeded; i++) {
            cout << " "; // Column ki width poori karne ke liye spaces print karein
        }
    }
    else {
        cout << " "; // Agar text lamba ho to kam az kam 1 space lazmi dein
    }
}

// ============================================================================
// 1. CORE DATA MODELS (Customer aur Parcel ke Structures)
// ============================================================================

// Customer ka record store karne ke liye Node structure (Singly Linked List mein use hoga)
struct Customer {
    int customerId;          // Har customer ki unique ID
    string fullName;         // Customer ka poora naam
    string phoneNumber;      // Contact number
    string homeAddress;      // Delivery ya ghar ka pata
    Customer* nextCustomer;  // Agle customer node ka memory address (pointer)

    // Constructor: Jab 'new Customer(...)' banega to yeh values initialize karega
    Customer(int id, string name, string phone, string address) {
        customerId = id;
        fullName = name;
        phoneNumber = phone;
        homeAddress = address;
        nextCustomer = nullptr; // Shuru mein agla node koi nahi hota
    }
};

// Parcel ki tamam maloomat store karne ke liye structure
struct Parcel {
    int trackingId;          // Unique tracking number (Search aur Trees ki key)
    int customerId;          // Kis customer ka parcel hai
    string sourceCity;       // Kahan se parcel uthana hai
    string destinationCity;  // Kahan pohanchana hai
    double parcelWeight;     // Wazan (kg mein)
    int priorityLevel;       // 1 = Sab se urgent, 2 = High, 3 = Normal
    string currentStatus;    // Parcel ki mojooda halat (Registered, Queued, In Transit, Delivered)

    // Constructor: Naya parcel banate waqt default status "Registered" rakhta hai
    Parcel(int tId, int cId, string src, string dest, double weight, int priority) {
        trackingId = tId;
        customerId = cId;
        sourceCity = src;
        destinationCity = dest;
        parcelWeight = weight;
        priorityLevel = priority;
        currentStatus = "Registered";
    }
};

// ============================================================================
// 2. SINGLY LINKED LISTS (Customer Records aur Completed Delivery History)
// ============================================================================

// Customers ko dynamic memory mein store karne ke liye Custom Singly Linked List
class CustomerList {
private:
    Customer* head;      // List ke pehle customer node ka pointer
    int totalCustomers;  // Kul kitne customers register ho chuke hain

public:
    CustomerList() {
        head = nullptr;
        totalCustomers = 0;
    }

    // Destructor: Program band hote waqt sari dynamic memory free karta hai (No Memory Leak)
    ~CustomerList() {
        Customer* current = head;
        while (current != nullptr) {
            Customer* temp = current;         // Mojooda node ka address mehfooz karein
            current = current->nextCustomer;  // Agle node par jayein
            delete temp;                      // Pichla node memory se delete karein
        }
    }

    // Linear Search: Linked list mein shuru se aakhir tak customer ID dhoondta hai - O(n)
    Customer* findCustomer(int id) {
        Customer* current = head;
        while (current != nullptr) {
            if (current->customerId == id) {
                return current; // Customer mil gaya, uska pointer wapas bhejein
            }
            current = current->nextCustomer;
        }
        return nullptr; // Customer nahi mila
    }

    // Insert at Head: Naye customer ko list ke shuru mein O(1) time mein add karta hai
    bool addCustomer(int id, string name, string phone, string address) {
        // Pehle check karein ke is ID ka customer pehle se to mojood nahi
        if (findCustomer(id) != nullptr) {
            return false; // Duplicate ID allowed nahi
        }

        // Dynamic memory ('new') par naya customer node banayein
        Customer* newCustomer = new Customer(id, name, phone, address);
        newCustomer->nextCustomer = head; // Naye node ko purane head se jorein
        head = newCustomer;               // Ab naya node hi head ban gaya
        totalCustomers++;
        return true;
    }

    int getCount() {
        return totalCustomers;
    }
};

// Mukammal shuda deliveries ki history rakhne ke liye Linked List ka Node
struct HistoryNode {
    int trackingId;          // Delivered parcel ki ID
    string deliverySummary;  // Route aur customer ki detail
    HistoryNode* nextNode;   // Agle history record ka pointer

    HistoryNode(int tId, string summary) {
        trackingId = tId;
        deliverySummary = summary;
        nextNode = nullptr;
    }
};

// Completed deliveries ka log maintain karne wali Linked List
class DeliveryHistory {
private:
    HistoryNode* head; // Sab se taza (latest) delivered parcel ka pointer

public:
    DeliveryHistory() {
        head = nullptr;
    }

    // Destructor: Tamam history nodes ko delete karta hai
    ~DeliveryHistory() {
        while (head != nullptr) {
            HistoryNode* temp = head;
            head = head->nextNode;
            delete temp;
        }
    }

    // Jab parcel deliver ho jaye to list ke shuru mein record add karta hai - O(1)
    void addRecord(int tId, string summary) {
        HistoryNode* newNode = new HistoryNode(tId, summary);
        newNode->nextNode = head;
        head = newNode;
    }

    // Agar user 'Undo' kare to specific tracking ID ka record history se delete karta hai - O(n)
    void removeRecord(int tId) {
        HistoryNode* current = head;
        HistoryNode* previous = nullptr;

        while (current != nullptr) {
            if (current->trackingId == tId) {
                if (previous == nullptr) {
                    head = current->nextNode; // Agar pehla node hi delete karna ho
                }
                else {
                    previous->nextNode = current->nextNode; // Beech ya aakhir ka node bypass karein
                }
                delete current; // Memory free karein
                return;
            }
            previous = current;
            current = current->nextNode;
        }
    }

    // Tamam completed deliveries ko screen par print karta hai
    void displayHistory() {
        if (head == nullptr) {
            cout << "No completed deliveries recorded yet.\n";
            return;
        }

        cout << "\n--- Completed Delivery History ---\n";
        HistoryNode* current = head;
        while (current != nullptr) {
            cout << "Tracking ID: " << current->trackingId << " | " << current->deliverySummary << "\n";
            current = current->nextNode;
        }
    }
};

// ============================================================================
// 3. HASH TABLE WITH LINEAR PROBING (Fast O(1) Average Parcel Lookup)
// ============================================================================

class ParcelHashTable {
private:
    static const int TABLE_SIZE = 101; // Prime number table size taake collisions kam hon
    Parcel* parcelSlots[TABLE_SIZE];   // Dynamic Parcel pointers ka array
    bool isDeleted[TABLE_SIZE];        // Tombstone array: batata hai ke pehle yahan data tha jo delete hua
    int totalParcels;                  // Table mein total kitne parcels hain

    // Hash Function: Tracking ID ko array ke valid index (0 se 100) mein badalta hai
    int computeHash(int key) {
        int hashIndex = key % TABLE_SIZE;
        if (hashIndex < 0) {
            hashIndex = hashIndex + TABLE_SIZE; // Negative key ko positive index banayein
        }
        return hashIndex;
    }

public:
    ParcelHashTable() {
        totalParcels = 0;
        for (int i = 0; i < TABLE_SIZE; i++) {
            parcelSlots[i] = nullptr; // Shuru mein sare slots khali hain
            isDeleted[i] = false;
        }
    }

    // Destructor: Hash table mein store tamam dynamic Parcel objects ko delete karta hai
    ~ParcelHashTable() {
        for (int i = 0; i < TABLE_SIZE; i++) {
            if (parcelSlots[i] != nullptr) {
                delete parcelSlots[i];
            }
        }
    }

    // Linear Probing Search: Average O(1) time mein tracking ID se parcel dhoondta hai
    Parcel* searchParcel(int trackingId) {
        int index = computeHash(trackingId); // Pehle hash index nikalen
        int startIndex = index;              // Loop rokne ke liye starting point yaad rakhein

        // Jab tak khali slot na mile (ya deleted slot aata rahe), aage check karte rahein
        while (parcelSlots[index] != nullptr || isDeleted[index] == true) {
            if (parcelSlots[index] != nullptr) {
                if (parcelSlots[index]->trackingId == trackingId) {
                    return parcelSlots[index]; // Parcel mil gaya!
                }
            }
            index = (index + 1) % TABLE_SIZE; // Collision ki surat mein agla slot check karein (Circular)
            if (index == startIndex) {
                break; // Poora table ghoom liya, nahi mila
            }
        }
        return nullptr;
    }

    // Linear Probing Insert: Collision hone par agla khali slot dhoond kar parcel rakhta hai
    bool insertParcel(Parcel* newParcel) {
        if (totalParcels >= TABLE_SIZE - 1) {
            return false; // Table full ho chuka hai
        }
        if (searchParcel(newParcel->trackingId) != nullptr) {
            return false; // Duplicate tracking ID allowed nahi
        }

        int index = computeHash(newParcel->trackingId);
        // Jab tak khali jagah nahi milti, agle index par jump karein
        while (parcelSlots[index] != nullptr) {
            index = (index + 1) % TABLE_SIZE;
        }

        parcelSlots[index] = newParcel;
        isDeleted[index] = false;
        totalParcels++;
        return true;
    }

    // Table ke tamam occupied slots ko formatted table mein print karta hai
    void displayAllParcels() {
        if (totalParcels == 0) {
            cout << "No parcels registered in the system.\n";
            return;
        }

        cout << "\n----------------------------------------------------------------------------------------\n";
        printColumn("TrackID", 10);
        printColumn("CustID", 10);
        printColumn("Source", 18);
        printColumn("Destination", 18);
        printColumn("Weight", 10);
        printColumn("Priority", 10);
        cout << "Status\n";
        cout << "----------------------------------------------------------------------------------------\n";

        for (int i = 0; i < TABLE_SIZE; i++) {
            if (parcelSlots[i] != nullptr) {
                Parcel* item = parcelSlots[i];
                printColumn(to_string(item->trackingId), 10);
                printColumn(to_string(item->customerId), 10);
                printColumn(item->sourceCity, 18);
                printColumn(item->destinationCity, 18);
                printColumn(to_string(item->parcelWeight).substr(0, 4), 10);
                printColumn(to_string(item->priorityLevel), 10);
                cout << item->currentStatus << "\n";
            }
        }
        cout << "----------------------------------------------------------------------------------------\n";
    }

    int getCount() {
        return totalParcels;
    }
};

// ============================================================================
// 4. CUSTOM QUEUE - FIFO (Normal Deliveries aur Graph BFS ke liye)
// ============================================================================

struct QueueNode {
    int value;           // Parcel ID ya Graph Location Index
    QueueNode* nextNode; // Agle node ka pointer

    QueueNode(int val) {
        value = val;
        nextNode = nullptr;
    }
};

// Linked-List based Queue: First-In, First-Out (FIFO) usool par chalti hai
class CustomQueue {
private:
    QueueNode* frontNode; // Jahan se item nikala jata hai (Dequeue)
    QueueNode* rearNode;  // Jahan naya item lagaya jata hai (Enqueue)
    int queueSize;

public:
    CustomQueue() {
        frontNode = nullptr;
        rearNode = nullptr;
        queueSize = 0;
    }

    ~CustomQueue() {
        while (!isEmpty()) {
            dequeue();
        }
    }

    bool isEmpty() {
        if (frontNode == nullptr) {
            return true;
        }
        return false;
    }

    int getSize() {
        return queueSize;
    }

    // Enqueue: Line ke aakhir (rear) mein naya element add karta hai - O(1)
    void enqueue(int val) {
        QueueNode* newNode = new QueueNode(val);
        if (rearNode == nullptr) {
            // Agar queue pehle bilkul khali thi to front aur rear dono yahi node honge
            frontNode = newNode;
            rearNode = newNode;
        }
        else {
            rearNode->nextNode = newNode; // Purane aakhri node ko naye se jorein
            rearNode = newNode;           // Rear pointer ko update karein
        }
        queueSize++;
    }

    // Dequeue: Line ke shuru (front) se element nikalta hai - O(1)
    int dequeue() {
        if (isEmpty()) {
            return -1;
        }
        QueueNode* temp = frontNode;
        int frontValue = temp->value;
        frontNode = frontNode->nextNode; // Front ko agle node par le jayein

        if (frontNode == nullptr) {
            rearNode = nullptr; // Agar aakhri element bhi nikal gaya to rear ko null karein
        }
        delete temp;
        queueSize--;
        return frontValue;
    }

    void displayQueue() {
        if (isEmpty()) {
            cout << "  [Empty]\n";
            return;
        }
        QueueNode* current = frontNode;
        while (current != nullptr) {
            cout << "  -> Parcel ID: " << current->value << "\n";
            current = current->nextNode;
        }
    }
};

// ============================================================================
// 5. CUSTOM MIN-HEAP (Urgent Deliveries with Arrival-Order Tie-Breaking)
// ============================================================================

struct UrgentRequest {
    int trackingId;     // Parcel ki ID
    int priorityLevel;  // Chhota number = Zyada urgent (e.g. 1 sab se upar)
    int arrivalNumber;  // Agar priority same ho to pehle aane wale ko tarjeeh dene ke liye
};

// Array-based Binary Min-Heap: Sab se zyada urgent parcel hamesha index 0 par rehta hai
class UrgentMinHeap {
private:
    UrgentRequest heapArray[100]; // Complete binary tree ko array mein store kiya hai
    int heapSize;                 // Mojooda elements ki tadad
    int arrivalCounter;           // Har request ko barhta hua serial number deta hai

    // Comparison Logic: Decide karta hai ke requestA ko requestB se pehle bhejna hai ya nahi
    bool hasHigherUrgency(UrgentRequest requestA, UrgentRequest requestB) {
        if (requestA.priorityLevel != requestB.priorityLevel) {
            // Jis ka priority number chhota hai woh zyada urgent hai
            return requestA.priorityLevel < requestB.priorityLevel;
        }
        // Agar priority barabar hai to jis ka arrivalNumber chhota hai (pehle aaya) woh jeetega
        return requestA.arrivalNumber < requestB.arrivalNumber;
    }

    // Heapify Up: Naya element neeche add hone ke baad usay uski sahi jagah upar le jata hai - O(log n)
    void heapifyUp(int index) {
        while (index > 0) {
            int parentIndex = (index - 1) / 2; // Array mein parent ka formula
            if (hasHigherUrgency(heapArray[index], heapArray[parentIndex])) {
                // Agar child parent se zyada urgent hai to dono ko swap karein
                UrgentRequest temp = heapArray[index];
                heapArray[index] = heapArray[parentIndex];
                heapArray[parentIndex] = temp;
                index = parentIndex; // Ab parent ki position se upar check karein
            }
            else {
                break; // Heap property theek ho gayi
            }
        }
    }

    // Heapify Down: Root nikalne ke baad aakhri element ko top par rakh kar neeche set karta hai - O(log n)
    void heapifyDown(int index) {
        while (true) {
            int smallestIndex = index;
            int leftChild = 2 * index + 1;  // Left child ka formula
            int rightChild = 2 * index + 2; // Right child ka formula

            // Check karein kya left child zyada urgent hai
            if (leftChild < heapSize && hasHigherUrgency(heapArray[leftChild], heapArray[smallestIndex])) {
                smallestIndex = leftChild;
            }
            // Check karein kya right child sab se zyada urgent hai
            if (rightChild < heapSize && hasHigherUrgency(heapArray[rightChild], heapArray[smallestIndex])) {
                smallestIndex = rightChild;
            }

            // Agar parent khud sab se urgent nahi hai to chhote child se swap karein
            if (smallestIndex != index) {
                UrgentRequest temp = heapArray[index];
                heapArray[index] = heapArray[smallestIndex];
                heapArray[smallestIndex] = temp;
                index = smallestIndex;
            }
            else {
                break;
            }
        }
    }

public:
    UrgentMinHeap() {
        heapSize = 0;
        arrivalCounter = 0;
    }

    bool isEmpty() {
        if (heapSize == 0) {
            return true;
        }
        return false;
    }

    int getSize() {
        return heapSize;
    }

    // Urgent request ko heap mein insert karta hai - O(log n)
    void insertRequest(int trackingId, int priority) {
        if (heapSize >= 100) {
            cout << "Urgent priority queue is full!\n";
            return;
        }
        arrivalCounter++;
        heapArray[heapSize].trackingId = trackingId;
        heapArray[heapSize].priorityLevel = priority;
        heapArray[heapSize].arrivalNumber = arrivalCounter;

        heapifyUp(heapSize); // Neeche se upar ki taraf heap balance karein
        heapSize++;
    }

    // Sab se zyada urgent parcel (root) ko nikalta hai - O(log n)
    int extractMostUrgent() {
        if (isEmpty()) {
            return -1;
        }
        int topTrackingId = heapArray[0].trackingId; // Root par sab se urgent parcel hota hai
        heapArray[0] = heapArray[heapSize - 1];      // Aakhri element ko root par layein
        heapSize--;
        heapifyDown(0);                              // Upar se neeche heap ko dubara set karein
        return topTrackingId;
    }

    void displayHeap() {
        if (isEmpty()) {
            cout << "  [Empty]\n";
            return;
        }
        for (int i = 0; i < heapSize; i++) {
            cout << "  -> Parcel ID: " << heapArray[i].trackingId
                << " (Priority: " << heapArray[i].priorityLevel << ")\n";
        }
    }
};

// ============================================================================
// 6. CUSTOM STACK - LIFO (Undo Last Status-Changing Operation)
// ============================================================================

struct UndoRecord {
    int trackingId;          // Kis parcel ka status badla tha
    string oldStatus;        // Badalne se pehle kya status tha
    string updatedStatus;    // Badalne ke baad kya status hua
    UndoRecord* nextRecord;  // Neeche wale stack element ka pointer

    UndoRecord(int tId, string prevStatus, string newStatus) {
        trackingId = tId;
        oldStatus = prevStatus;
        updatedStatus = newStatus;
        nextRecord = nullptr;
    }
};

// Linked-List based Stack: Last-In, First-Out (LIFO) - Aakhri kaam sab se pehle reverse hoga
class UndoStack {
private:
    UndoRecord* topRecord; // Stack ke sab se upar wale action ka pointer

public:
    UndoStack() {
        topRecord = nullptr;
    }

    ~UndoStack() {
        while (!isEmpty()) {
            UndoRecord* temp = popAction();
            delete temp;
        }
    }

    bool isEmpty() {
        if (topRecord == nullptr) {
            return true;
        }
        return false;
    }

    // Push: Jab bhi kisi parcel ka status badle, usay stack ke top par save karein - O(1)
    void pushAction(int tId, string prevStatus, string newStatus) {
        UndoRecord* newNode = new UndoRecord(tId, prevStatus, newStatus);
        newNode->nextRecord = topRecord;
        topRecord = newNode;
    }

    // Pop: Aakhri action ko stack ke top se nikal kar wapas deta hai - O(1)
    UndoRecord* popAction() {
        if (isEmpty()) {
            return nullptr;
        }
        UndoRecord* temp = topRecord;
        topRecord = topRecord->nextRecord;
        return temp;
    }
};

// ============================================================================
// 7. BINARY SEARCH TREE (BST) & AVL TREE (Balanced Parcel Index)
// ============================================================================

struct TreeNode {
    Parcel* parcelPtr;     // Parcel data ka pointer
    TreeNode* leftChild;   // Chhoti tracking ID wala subtree
    TreeNode* rightChild;  // Bari tracking ID wala subtree
    int nodeHeight;        // Node ki height (AVL balancing ke liye)

    TreeNode(Parcel* p) {
        parcelPtr = p;
        leftChild = nullptr;
        rightChild = nullptr;
        nodeHeight = 1; // Naye leaf node ki height hamesha 1 hoti hai
    }
};

// Standard Binary Search Tree: Bina balancing ke insert karta hai (Skewed ho sakta hai)
class ParcelBST {
private:
    TreeNode* rootNode;

    // Chhoti ID left par aur bari ID right par insert hoti hai
    TreeNode* insertRecursive(TreeNode* current, Parcel* newParcel) {
        if (current == nullptr) {
            return new TreeNode(newParcel);
        }
        if (newParcel->trackingId < current->parcelPtr->trackingId) {
            current->leftChild = insertRecursive(current->leftChild, newParcel);
        }
        else if (newParcel->trackingId > current->parcelPtr->trackingId) {
            current->rightChild = insertRecursive(current->rightChild, newParcel);
        }
        return current;
    }

    // Tree ki total height calculate karta hai (Root se sab se door leaf tak)
    int calculateHeight(TreeNode* current) {
        if (current == nullptr) {
            return 0;
        }
        int leftHeight = calculateHeight(current->leftChild);
        int rightHeight = calculateHeight(current->rightChild);
        if (leftHeight > rightHeight) {
            return 1 + leftHeight;
        }
        else {
            return 1 + rightHeight;
        }
    }
      
    // In-Order Traversal (Left -> Root -> Right): Parcels ko ascending order mein print karta hai
    void inorderRecursive(TreeNode* current) {
        if (current == nullptr) {
            return;
        }
        inorderRecursive(current->leftChild);
        cout << current->parcelPtr->trackingId << " ";
        inorderRecursive(current->rightChild);
    }

    // Post-Order Traversal se poora tree memory se delete karta hai
    void destroyTree(TreeNode* current) {
        if (current == nullptr) {
            return;
        }
        destroyTree(current->leftChild);
        destroyTree(current->rightChild);
        delete current;
    }

public:
    ParcelBST() {
        rootNode = nullptr;
    }

    ~ParcelBST() {
        destroyTree(rootNode);
    }

    void insert(Parcel* newParcel) {
        rootNode = insertRecursive(rootNode, newParcel);
    }

    int getHeight() {
        return calculateHeight(rootNode);
    }

    void displayInorder() {
        inorderRecursive(rootNode);
        cout << "\n";
    }
};

// Self-Balancing AVL Tree: Rotations ke zariye height ko hamesha O(log n) rakhta hai
class ParcelAVL {
private:
    TreeNode* rootNode;

    int getNodeHeight(TreeNode* node) {
        if (node == nullptr) {
            return 0;
        }
        return node->nodeHeight;
    }

    int getMax(int a, int b) {
        if (a > b) {
            return a;
        }
        return b;
    }

    // Balance Factor = Left Height - Right Height (Valid range: -1, 0, +1)
    int getBalanceFactor(TreeNode* node) {
        if (node == nullptr) {
            return 0;
        }
        return getNodeHeight(node->leftChild) - getNodeHeight(node->rightChild);
    }

    // Right Rotation (LL Case fix karne ke liye)
    TreeNode* rotateRight(TreeNode* y) {
        TreeNode* x = y->leftChild;
        TreeNode* subTree = x->rightChild;

        // Rotation perform karein
        x->rightChild = y;
        y->leftChild = subTree;

        // Heights update karein
        y->nodeHeight = getMax(getNodeHeight(y->leftChild), getNodeHeight(y->rightChild)) + 1;
        x->nodeHeight = getMax(getNodeHeight(x->leftChild), getNodeHeight(x->rightChild)) + 1;
        return x; // Naya root wapas bhejein
    }

    // Left Rotation (RR Case fix karne ke liye)
    TreeNode* rotateLeft(TreeNode* x) {
        TreeNode* y = x->rightChild;
        TreeNode* subTree = y->leftChild;

        // Rotation perform karein
        y->leftChild = x;
        x->rightChild = subTree;

        // Heights update karein
        x->nodeHeight = getMax(getNodeHeight(x->leftChild), getNodeHeight(x->rightChild)) + 1;
        y->nodeHeight = getMax(getNodeHeight(y->leftChild), getNodeHeight(y->rightChild)) + 1;
        return y; // Naya root wapas bhejein
    }

    // Insert ke baad balance factor check kar ke zaroorat parne par 4 cases mein rotate karta hai
    TreeNode* insertRecursive(TreeNode* node, Parcel* newParcel) {
        if (node == nullptr) {
            return new TreeNode(newParcel);
        }

        if (newParcel->trackingId < node->parcelPtr->trackingId) {
            node->leftChild = insertRecursive(node->leftChild, newParcel);
        }
        else if (newParcel->trackingId > node->parcelPtr->trackingId) {
            node->rightChild = insertRecursive(node->rightChild, newParcel);
        }
        else {
            return node; // Duplicate ID ignored
        }

        // Mojooda node ki height update karein
        node->nodeHeight = 1 + getMax(getNodeHeight(node->leftChild), getNodeHeight(node->rightChild));
        int balance = getBalanceFactor(node);

        // Case 1: Left-Left Imbalance -> Single Right Rotation
        if (balance > 1 && newParcel->trackingId < node->leftChild->parcelPtr->trackingId) {
            return rotateRight(node);
        }

        // Case 2: Right-Right Imbalance -> Single Left Rotation
        if (balance < -1 && newParcel->trackingId > node->rightChild->parcelPtr->trackingId) {
            return rotateLeft(node);
        }

        // Case 3: Left-Right Imbalance -> Pehle Left Rotate, phir Right Rotate
        if (balance > 1 && newParcel->trackingId > node->leftChild->parcelPtr->trackingId) {
            node->leftChild = rotateLeft(node->leftChild);
            return rotateRight(node);
        }

        // Case 4: Right-Left Imbalance -> Pehle Right Rotate, phir Left Rotate
        if (balance < -1 && newParcel->trackingId < node->rightChild->parcelPtr->trackingId) {
            node->rightChild = rotateRight(node->rightChild);
            return rotateLeft(node);
        }

        return node;
    }

    void inorderRecursive(TreeNode* current) {
        if (current == nullptr) {
            return;
        }
        inorderRecursive(current->leftChild);
        cout << current->parcelPtr->trackingId << " ";
        inorderRecursive(current->rightChild);
    }

    void destroyTree(TreeNode* current) {
        if (current == nullptr) {
            return;
        }
        destroyTree(current->leftChild);
        destroyTree(current->rightChild);
        delete current;
    }

public:
    ParcelAVL() {
        rootNode = nullptr;
    }

    ~ParcelAVL() {
        destroyTree(rootNode);
    }

    void insert(Parcel* newParcel) {
        rootNode = insertRecursive(rootNode, newParcel);
    }

    int getHeight() {
        return getNodeHeight(rootNode);
    }

    void displayInorder() {
        inorderRecursive(rootNode);
        cout << "\n";
    }
};

// ============================================================================
// 8. CITY ROAD NETWORK GRAPH (Adjacency List & Matrix, BFS, DFS, Dijkstra, MST)
// ============================================================================

// Adjacency List ke liye Linked List Node (Har sarak/edge ko represent karta hai)
struct RoadEdgeNode {
    int destinationIndex;   // Jis location tak sarak jati hai uska index
    int roadDistance;       // Sarak ka fasla (weight in km)
    RoadEdgeNode* nextEdge; // Is shehar se nikalne wali agli sarak

    RoadEdgeNode(int destIdx, int dist) {
        destinationIndex = destIdx;
        roadDistance = dist;
        nextEdge = nullptr;
    }
};

class CityGraph {
private:
    static const int MAX_LOCATIONS = 25;   // Zyada se zyada 25 shehar/locations
    static const int INFINITY_DIST = 999999; // Jab do jagahon mein direct sarak na ho

    string locationNames[MAX_LOCATIONS];         // Vertices ke naam (e.g. Warehouse, Airport)
    int adjMatrix[MAX_LOCATIONS][MAX_LOCATIONS]; // 2D Array representation
    RoadEdgeNode* adjList[MAX_LOCATIONS];        // Array of Linked Lists representation
    int totalLocations;

    // DFS Helper: Recursion (Implicit Stack) use kar ke gehrai mein graph visit karta hai
    void dfsRecursive(int currentIndex, bool visitedLocation[]) {
        visitedLocation[currentIndex] = true; // Is jagah ko visited mark karein
        cout << locationNames[currentIndex] << " -> ";

        // Is jagah se juri tamam sarkon ko ek ek kar ke explore karein
        RoadEdgeNode* edge = adjList[currentIndex];
        while (edge != nullptr) {
            if (!visitedLocation[edge->destinationIndex]) {
                dfsRecursive(edge->destinationIndex, visitedLocation);
            }
            edge = edge->nextEdge;
        }
    }

public:
    CityGraph() {
        totalLocations = 0;
        for (int i = 0; i < MAX_LOCATIONS; i++) {
            adjList[i] = nullptr;
            for (int j = 0; j < MAX_LOCATIONS; j++) {
                if (i == j) {
                    adjMatrix[i][j] = 0; // Apne aap se fasla 0 hota hai
                }
                else {
                    adjMatrix[i][j] = INFINITY_DIST; // Shuru mein koi direct road nahi
                }
            }
        }
    }

    // Destructor: Adjacency list ki tamam dynamic edge nodes delete karta hai
    ~CityGraph() {
        for (int i = 0; i < totalLocations; i++) {
            RoadEdgeNode* current = adjList[i];
            while (current != nullptr) {
                RoadEdgeNode* temp = current;
                current = current->nextEdge;
                delete temp;
            }
        }
    }

    // Location ke naam se uska array index (0, 1, 2...) dhoondta hai
    int getLocationIndex(string name) {
        for (int i = 0; i < totalLocations; i++) {
            if (locationNames[i] == name) {
                return i;
            }
        }
        return -1; // Location nahi mili
    }

    // Graph mein naya Vertex (Location) add karta hai
    bool addLocation(string name) {
        if (totalLocations >= MAX_LOCATIONS) {
            return false;
        }
        if (getLocationIndex(name) != -1) {
            return false; // Duplicate location allowed nahi
        }
        locationNames[totalLocations] = name;
        totalLocations++;
        return true;
    }

    // Do locations ke darmiyan Undirected (Two-Way) Weighted Edge add karta hai
    bool addRoad(string sourceName, string destName, int distance) {
        int srcIdx = getLocationIndex(sourceName);
        int destIdx = getLocationIndex(destName);

        if (srcIdx == -1 || destIdx == -1 || distance <= 0) {
            return false;
        }

        // 1. Adjacency Matrix mein dono taraf distance update karein
        adjMatrix[srcIdx][destIdx] = distance;
        adjMatrix[destIdx][srcIdx] = distance;

        // 2. Adjacency List mein dono taraf linked list node add karein
        RoadEdgeNode* forwardEdge = new RoadEdgeNode(destIdx, distance);
        forwardEdge->nextEdge = adjList[srcIdx];
        adjList[srcIdx] = forwardEdge;

        RoadEdgeNode* backwardEdge = new RoadEdgeNode(srcIdx, distance);
        backwardEdge->nextEdge = adjList[destIdx];
        adjList[destIdx] = backwardEdge;

        return true;
    }

    // File Handling: network.txt se locations aur roads load karta hai
    void loadNetworkFromFile(string fileName) {
        ifstream checkFile(fileName);
        // Agar file pehle se folder mein nahi hai to khud default network.txt bana dein
        if (!checkFile.is_open()) {
            ofstream createFile(fileName);
            createFile << "8\n";
            createFile << "Warehouse\nCity Center\nUniversity\nHospital\nAirport\nRailway Station\nIndustrial Area\nResidential Area\n";
            createFile << "9\n";
            createFile << "Warehouse|City Center|5\n";
            createFile << "Warehouse|Industrial Area|7\n";
            createFile << "City Center|University|6\n";
            createFile << "City Center|Railway Station|4\n";
            createFile << "City Center|Hospital|8\n";
            createFile << "University|Airport|7\n";
            createFile << "Hospital|Residential Area|5\n";
            createFile << "Railway Station|Residential Area|6\n";
            createFile << "Industrial Area|Airport|12\n";
            createFile.close();
        }
        else {
            checkFile.close();
        }

        // Ab file open kar ke data read karein
        ifstream inputFile(fileName);
        if (!inputFile.is_open()) {
            cout << "Error: Could not open " << fileName << "\n";
            return;
        }

        int locationCount = 0;
        inputFile >> locationCount; // Pehli line se locations ki tadad parhein
        inputFile.ignore();

        for (int i = 0; i < locationCount; i++) {
            string locName;
            getline(inputFile, locName);
            if (!locName.empty() && locName.back() == '\r') {
                locName.pop_back(); // Windows carriage return hatayein
            }
            addLocation(locName);
        }

        int roadCount = 0;
        inputFile >> roadCount; // Roads ki tadad parhein
        inputFile.ignore();

        for (int i = 0; i < roadCount; i++) {
            string line;
            getline(inputFile, line);
            if (!line.empty() && line.back() == '\r') {
                line.pop_back();
            }

            // "Source|Destination|Distance" line ko '|' ke zariye 3 hisson mein torein
            size_t firstBar = line.find('|');
            size_t secondBar = line.find('|', firstBar + 1);
            if (firstBar != string::npos && secondBar != string::npos) {
                string src = line.substr(0, firstBar);
                string dest = line.substr(firstBar + 1, secondBar - firstBar - 1);
                int dist = stoi(line.substr(secondBar + 1)); // String ko integer mein badlein
                addRoad(src, dest, dist);
            }
        }
        inputFile.close();
        cout << "[System] Loaded " << locationCount << " locations and " << roadCount << " roads from '" << fileName << "'.\n";
    }

    // Graph ki dono representations (Adjacency List aur Adjacency Matrix) dikhata hai
    void displayNetwork() {
        cout << "\n=== CITY ROAD NETWORK (Adjacency List) ===\n";
        for (int i = 0; i < totalLocations; i++) {
            printColumn(locationNames[i], 18);
            cout << ": ";
            RoadEdgeNode* current = adjList[i];
            if (current == nullptr) {
                cout << "No roads connected";
            }
            while (current != nullptr) {
                cout << "[" << locationNames[current->destinationIndex] << " (" << current->roadDistance << " km)] ";
                current = current->nextEdge;
            }
            cout << "\n";
        }

        cout << "\n=== ADJACENCY MATRIX (Distances in km, '-' = No Direct Road) ===\n";
        printColumn("", 16);
        for (int i = 0; i < totalLocations; i++) {
            printColumn(locationNames[i].substr(0, 10), 12);
        }
        cout << "\n";

        for (int i = 0; i < totalLocations; i++) {
            printColumn(locationNames[i].substr(0, 14), 16);
            for (int j = 0; j < totalLocations; j++) {
                if (adjMatrix[i][j] == INFINITY_DIST) {
                    printColumn("-", 12);
                }
                else {
                    printColumn(to_string(adjMatrix[i][j]), 12);
                }
            }
            cout << "\n";
        }
    }

    // Breadth-First Search (BFS): CustomQueue use kar ke level-by-level traversal karta hai - O(V + E)
    void runBFS(string startName, string targetName) {
        int startIndex = getLocationIndex(startName);
        if (startIndex == -1) {
            cout << "Start location not found in network!\n";
            return;
        }

        bool visitedLocation[MAX_LOCATIONS];
        for (int i = 0; i < MAX_LOCATIONS; i++) {
            visitedLocation[i] = false;
        }

        CustomQueue bfsQueue;
        visitedLocation[startIndex] = true;
        bfsQueue.enqueue(startIndex);

        cout << "\nBFS Traversal starting from " << startName << ":\n";
        while (!bfsQueue.isEmpty()) {
            int currentIdx = bfsQueue.dequeue(); // Queue se agla shehar nikalen
            cout << locationNames[currentIdx];

            // Is ke tamam qareebi neighbors ko queue mein dalein
            RoadEdgeNode* edge = adjList[currentIdx];
            while (edge != nullptr) {
                if (!visitedLocation[edge->destinationIndex]) {
                    visitedLocation[edge->destinationIndex] = true;
                    bfsQueue.enqueue(edge->destinationIndex);
                }
                edge = edge->nextEdge;
            }

            if (!bfsQueue.isEmpty()) {
                cout << " -> ";
            }
        }
        cout << "\n";

        // Reachability Check: Dekhein kya targetLocation visit hui ya nahi
        if (targetName != "") {
            int targetIndex = getLocationIndex(targetName);
            if (targetIndex == -1) {
                cout << "Target location does not exist in network.\n";
            }
            else if (visitedLocation[targetIndex]) {
                cout << "Reachability Result: YES, " << targetName << " is reachable from " << startName << ".\n";
            }
            else {
                cout << "Reachability Result: NO, " << targetName << " is NOT reachable from " << startName << ".\n";
            }
        }
    }

    // Depth-First Search (DFS): Gehrai mein traversal aur reachability check - O(V + E)
    void runDFS(string startName, string targetName) {
        int startIndex = getLocationIndex(startName);
        if (startIndex == -1) {
            cout << "Start location not found in network!\n";
            return;
        }

        bool visitedLocation[MAX_LOCATIONS];
        for (int i = 0; i < MAX_LOCATIONS; i++) {
            visitedLocation[i] = false;
        }

        cout << "\nDFS Traversal starting from " << startName << ":\n";
        dfsRecursive(startIndex, visitedLocation);
        cout << "END\n";

        if (targetName != "") {
            int targetIndex = getLocationIndex(targetName);
            if (targetIndex == -1) {
                cout << "Target location does not exist in network.\n";
            }
            else if (visitedLocation[targetIndex]) {
                cout << "Reachability Result: YES, " << targetName << " is reachable from " << startName << ".\n";
            }
            else {
                cout << "Reachability Result: NO, " << targetName << " is NOT reachable from " << startName << ".\n";
            }
        }
    }

    // Dijkstra's Algorithm: Source se Destination tak sab se chhota rasta nikalta hai - O(V^2)
    void findShortestPath(string sourceName, string destName) {
        int srcIdx = getLocationIndex(sourceName);
        int destIdx = getLocationIndex(destName);

        if (srcIdx == -1 || destIdx == -1) {
            cout << "Invalid source or destination location!\n";
            return;
            if (srcIdx == destIdx) {
            cout << "\nSource and Destination are the same: " << sourceName << "\n";
            cout << "Total Distance: 0 km\n";
            return;
           }
        }

        int minDistance[MAX_LOCATIONS];      // Source se har location tak ka kam se kam fasla
        bool isFinalized[MAX_LOCATIONS];     // Jin locations ka shortest path final ho chuka hai
        int previousLocation[MAX_LOCATIONS]; // Rasta wapas reconstruct karne ke liye parent array

        for (int i = 0; i < totalLocations; i++) {
            minDistance[i] = INFINITY_DIST;
            isFinalized[i] = false;
            previousLocation[i] = -1;
        }

        minDistance[srcIdx] = 0; // Source ka apne aap se fasla 0 hai

        // Har step mein unvisited locations mein se sab se kam fasle wali location chunein
        for (int step = 0; step < totalLocations - 1; step++) {
            int smallestDist = INFINITY_DIST;
            int chosenIdx = -1;

            for (int v = 0; v < totalLocations; v++) {
                if (!isFinalized[v] && minDistance[v] < smallestDist) {
                    smallestDist = minDistance[v];
                    chosenIdx = v;
                }
            }

            if (chosenIdx == -1) {
                break; // Baqi locations reachable nahi hain
            }
            isFinalized[chosenIdx] = true;

            // Relaxation Step: Check karein kya chosenIdx se guzar kar agla shehar qareeb parta hai
            for (int v = 0; v < totalLocations; v++) {
                if (!isFinalized[v] && adjMatrix[chosenIdx][v] != INFINITY_DIST) {
                    int candidateDist = minDistance[chosenIdx] + adjMatrix[chosenIdx][v];
                    if (candidateDist < minDistance[v]) {
                        minDistance[v] = candidateDist;
                        previousLocation[v] = chosenIdx;
                    }
                }
            }
        }

        if (minDistance[destIdx] == INFINITY_DIST) {
            cout << "No route exists between " << sourceName << " and " << destName << ".\n";
            return;
        }

        // Destination se peeche ki taraf chal kar poora rasta array mein store karein
        int routePath[MAX_LOCATIONS];
        int pathLength = 0;
        for (int current = destIdx; current != -1; current = previousLocation[current]) {
            routePath[pathLength] = current;
            pathLength++;
        }

        // Array ko ulta print karein taake Source -> ... -> Destination dikhe
        cout << "\nSource: " << sourceName << "\n";
        cout << "Destination: " << destName << "\n";
        cout << "Recommended Route:\n";
        for (int i = pathLength - 1; i >= 0; i--) {
            cout << locationNames[routePath[i]];
            if (i > 0) {
                cout << " -> ";
            }
        }
        cout << "\nTotal Distance: " << minDistance[destIdx] << " km\n";
    }

    // Prim's Algorithm: Tamam locations ko jorne wala Minimum Spanning Tree (MST) banata hai - O(V^2)
    void generateMinimumNetwork() {
        if (totalLocations == 0) {
            cout << "City network is empty.\n";
            return;
        }

        int parentLocation[MAX_LOCATIONS]; // MST mein har node ka parent
        int edgeCost[MAX_LOCATIONS];       // MST se jorne wali sab se sasti sarak ka fasla
        bool includedInMST[MAX_LOCATIONS]; // Kya location MST mein shamil ho chuki hai

        for (int i = 0; i < totalLocations; i++) {
            edgeCost[i] = INFINITY_DIST;
            includedInMST[i] = false;
            parentLocation[i] = -1;
        }

        edgeCost[0] = 0; // Pehli location (Warehouse) se MST banana shuru karein

        for (int step = 0; step < totalLocations - 1; step++) {
            int minCost = INFINITY_DIST;
            int selectedIdx = -1;

            // Woh location chunein jo MST ke bahar ho aur sab se kam cost par jur rahi ho
            for (int v = 0; v < totalLocations; v++) {
                if (!includedInMST[v] && edgeCost[v] < minCost) {
                    minCost = edgeCost[v];
                    selectedIdx = v;
                }
            }

            if (selectedIdx == -1) {
                break;
            }
            includedInMST[selectedIdx] = true;

            // Nayi shamil hone wali location ke neighbors ki edge costs update karein
            for (int v = 0; v < totalLocations; v++) {
                if (adjMatrix[selectedIdx][v] != INFINITY_DIST && !includedInMST[v]) {
                    if (adjMatrix[selectedIdx][v] < edgeCost[v]) {
                        parentLocation[v] = selectedIdx;
                        edgeCost[v] = adjMatrix[selectedIdx][v];
                    }
                }
            }
        }

        cout << "\n=== MINIMUM COST DELIVERY NETWORK (MST) ===\n";
        int totalNetworkCost = 0;
        for (int i = 1; i < totalLocations; i++) {
            if (parentLocation[i] != -1) {
                int parentIdx = parentLocation[i];
                cout << locationNames[parentIdx] << " <--> " << locationNames[i]
                    << "  (" << adjMatrix[i][parentIdx] << " km)\n";
                totalNetworkCost = totalNetworkCost + adjMatrix[i][parentIdx];
            }
        }
        cout << "Total Minimum Network Cost: " << totalNetworkCost << " km\n";
    }
};

// ============================================================================
// 9. MAIN SYSTEM CONTROLLER (Tamam Data Structures ko Ek Jagah Integrate Karta Hai)
// ============================================================================

class RouteWiseSystem {
private:
    CustomerList customerRecords;       // Linked List: Customers ke liye
    ParcelHashTable parcelHash;         // Hash Table: Fast parcel search ke liye
    CustomQueue normalDeliveryQueue;    // Queue: Normal FIFO deliveries ke liye
    UrgentMinHeap urgentDeliveryHeap;   // Min-Heap: Urgent priority deliveries ke liye
    DeliveryHistory completedHistory;   // Linked List: Delivered parcels ki history ke liye
    UndoStack operationHistoryStack;    // Stack: Last operation undo karne ke liye
    ParcelBST bstParcelIndex;           // BST: Unbalanced sorted parcel index
    ParcelAVL avlParcelIndex;           // AVL Tree: Self-balanced sorted parcel index
    CityGraph cityNetwork;              // Graph: City locations aur roads ke liye

    int completedDeliveriesCount;

public:
    RouteWiseSystem() {
        completedDeliveriesCount = 0;
        initializeSystemData(); // Program start hote hi sample data aur file load karein
    }

    // Demo aur testing ke liye initial network, customers aur parcels load karta hai
    void initializeSystemData() {
        cityNetwork.loadNetworkFromFile("network.txt");

        customerRecords.addCustomer(101, "Ali Raza", "0300-1234567", "House 12, Residential Area");
        customerRecords.addCustomer(102, "Sara Khan", "0321-9876543", "Dept of CS, University");
        customerRecords.addCustomer(103, "Bilal Ahmed", "0333-5554443", "City Hospital Ward 4");

        // Ascending IDs (1001..1005) dalne se BST skew hoga aur AVL balance rahega (Viva demo ke liye best)
        int sampleTrackIds[5] = { 1001, 1002, 1003, 1004, 1005 };
        int sampleCustIds[5] = { 101, 102, 103, 101, 102 };
        string sampleDests[5] = { "Residential Area", "University", "Hospital", "Airport", "City Center" };
        double sampleWeights[5] = { 2.5, 1.2, 5.0, 3.8, 0.9 };
        int samplePriorities[5] = { 3, 1, 2, 1, 3 };

        for (int i = 0; i < 5; i++) {
            Parcel* newParcel = new Parcel(sampleTrackIds[i], sampleCustIds[i], "Warehouse",
                sampleDests[i], sampleWeights[i], samplePriorities[i]);
            parcelHash.insertParcel(newParcel);
            bstParcelIndex.insert(newParcel);
            avlParcelIndex.insert(newParcel);
        }
    }

    // Option 1: Naya customer register karta hai
    void handleRegisterCustomer() {
        int id;
        string name, phone, address;

        cout << "Enter Customer ID: ";
        cin >> id;
        cin.ignore();

        cout << "Enter Full Name: ";
        getline(cin, name);
        cout << "Enter Phone Number: ";
        getline(cin, phone);
        cout << "Enter Home Address: ";
        getline(cin, address);

        if (customerRecords.addCustomer(id, name, phone, address)) {
            cout << "Customer registered successfully!\n";
        }
        else {
            cout << "Error: Customer ID already exists.\n";
        }
    }

    // Option 2: Naya parcel register kar ke Hash Table, BST aur AVL teeno mein dalta hai
    void handleRegisterParcel() {
        int trackId, custId, priority;
        string srcCity, destCity;
        double weight;

        cout << "Enter Tracking ID: ";
        cin >> trackId;
        if (parcelHash.searchParcel(trackId) != nullptr) {
            cout << "Error: Tracking ID already exists.\n";
            return;
        }

        cout << "Enter Customer ID: ";
        cin >> custId;
        if (customerRecords.findCustomer(custId) == nullptr) {
            cout << "Error: Customer ID not found. Please register customer first.\n";
            return;
        }

        cin.ignore();
        cout << "Enter Source Location: ";
        getline(cin, srcCity);
        cout << "Enter Destination Location: ";
        getline(cin, destCity);

        // Verify karein ke dono shehar graph mein mojood hain
        if (cityNetwork.getLocationIndex(srcCity) == -1 || cityNetwork.getLocationIndex(destCity) == -1) {
            cout << "Error: Source or Destination does not exist in City Network.\n";
            return;
        }

        cout << "Enter Parcel Weight (kg): ";
        cin >> weight;
        cout << "Enter Priority Level (1 = Most Urgent, 2 = High, 3 = Normal): ";
        cin >> priority;

        Parcel* newParcel = new Parcel(trackId, custId, srcCity, destCity, weight, priority);
        parcelHash.insertParcel(newParcel);
        bstParcelIndex.insert(newParcel);
        avlParcelIndex.insert(newParcel);

        cout << "Parcel registered and indexed successfully!\n";
    }

    // Option 3: Hash Table ke zariye O(1) time mein parcel search karta hai
    void handleSearchParcel() {
        int trackId;
        cout << "Enter Tracking ID to search: ";
        cin >> trackId;

        Parcel* foundParcel = parcelHash.searchParcel(trackId);
        if (foundParcel == nullptr) {
            cout << "Parcel not found in system!\n";
            return;
        }

        cout << "\n--- Parcel Details (Hash Table Lookup) ---\n";
        cout << "Tracking ID : " << foundParcel->trackingId << "\n";
        cout << "Customer ID : " << foundParcel->customerId << "\n";
        cout << "Route       : " << foundParcel->sourceCity << " -> " << foundParcel->destinationCity << "\n";
        cout << "Weight      : " << foundParcel->parcelWeight << " kg\n";
        cout << "Priority    : " << foundParcel->priorityLevel << "\n";
        cout << "Status      : " << foundParcel->currentStatus << "\n";
    }

    // Option 4: Parcel ko Normal Queue (FIFO) mein bhejta hai aur Undo Stack mein record rakhta hai
    void handleAddNormalRequest() {
        int trackId;
        cout << "Enter Tracking ID for Normal Delivery: ";
        cin >> trackId;

        Parcel* parcel = parcelHash.searchParcel(trackId);
        if (parcel == nullptr) {
            cout << "Parcel not found!\n";
            return;
        }
        if (parcel->currentStatus != "Registered") {
            cout << "Parcel is already queued or processed (Current Status: " << parcel->currentStatus << ").\n";
            return;
        }

        operationHistoryStack.pushAction(trackId, parcel->currentStatus, "Queued (Normal)");
        parcel->currentStatus = "Queued (Normal)";
        normalDeliveryQueue.enqueue(trackId);

        cout << "Parcel " << trackId << " added to Normal Delivery Queue.\n";
    }

    // Option 5: Parcel ko Urgent Min-Heap mein bhejta hai aur Undo Stack mein record rakhta hai
    void handleAddUrgentRequest() {
        int trackId;
        cout << "Enter Tracking ID for Urgent Delivery: ";
        cin >> trackId;

        Parcel* parcel = parcelHash.searchParcel(trackId);
        if (parcel == nullptr) {
            cout << "Parcel not found!\n";
            return;
        }
        if (parcel->currentStatus != "Registered") {
            cout << "Parcel is already queued or processed (Current Status: " << parcel->currentStatus << ").\n";
            return;
        }

        operationHistoryStack.pushAction(trackId, parcel->currentStatus, "Queued (Urgent)");
        parcel->currentStatus = "Queued (Urgent)";
        urgentDeliveryHeap.insertRequest(trackId, parcel->priorityLevel);

        cout << "Parcel " << trackId << " added to Urgent Min-Heap (Priority: " << parcel->priorityLevel << ").\n";
    }

    // Option 6: Pehle Urgent Heap check karta hai, khali ho to Normal Queue se parcel dispatch karta hai
    void handleProcessNextDelivery() {
        int selectedTrackId = -1;
        string dispatchType = "";

        if (!urgentDeliveryHeap.isEmpty()) {
            selectedTrackId = urgentDeliveryHeap.extractMostUrgent();
            dispatchType = "URGENT";
        }
        else if (!normalDeliveryQueue.isEmpty()) {
            selectedTrackId = normalDeliveryQueue.dequeue();
            dispatchType = "NORMAL";
        }
        else {
            cout << "No pending deliveries in Urgent Heap or Normal Queue.\n";
            return;
        }

        Parcel* parcel = parcelHash.searchParcel(selectedTrackId);
        if (parcel != nullptr) {
            // Agar koi parcel Undo ki wajah se queue se revert ho chuka ho to usay skip karein
            if (parcel->currentStatus != "Queued (Urgent)" && parcel->currentStatus != "Queued (Normal)") {
                handleProcessNextDelivery();
                return;
            }

            operationHistoryStack.pushAction(selectedTrackId, parcel->currentStatus, "In Transit");
            parcel->currentStatus = "In Transit";

            cout << "\nDispatched [" << dispatchType << "] Parcel ID: " << selectedTrackId
                << " (" << parcel->sourceCity << " -> " << parcel->destinationCity << ")\n";
            // Rider ke liye shortest route bhi sath hi calculate kar ke dikhayein
            cityNetwork.findShortestPath(parcel->sourceCity, parcel->destinationCity);
        }
    }

    // Option 7: Parcel ko Delivered mark kar ke Delivery History Linked List mein dalta hai
    void handleMarkDelivered() {
        int trackId;
        cout << "Enter Tracking ID to mark as Delivered: ";
        cin >> trackId;

        Parcel* parcel = parcelHash.searchParcel(trackId);
        if (parcel == nullptr) {
            cout << "Parcel not found!\n";
            return;
        }
        if (parcel->currentStatus == "Delivered") {
            cout << "Parcel is already marked as Delivered.\n";
            return;
        }

        operationHistoryStack.pushAction(trackId, parcel->currentStatus, "Delivered");
        parcel->currentStatus = "Delivered";
        completedDeliveriesCount++;

        string summary = parcel->sourceCity + " -> " + parcel->destinationCity + " (Customer " + to_string(parcel->customerId) + ")";
        completedHistory.addRecord(trackId, summary);

        cout << "Parcel " << trackId << " marked as Delivered and added to Delivery History!\n";
    }

    // Option 8: Undo Stack se aakhri status change pop kar ke parcel ko purani halat mein lata hai
    void handleUndoLastOperation() {
        if (operationHistoryStack.isEmpty()) {
            cout << "Nothing to undo!\n";
            return;
        }

        UndoRecord* lastAction = operationHistoryStack.popAction();
        Parcel* parcel = parcelHash.searchParcel(lastAction->trackingId);

        if (parcel != nullptr) {
            // Agar 'Delivered' ko undo kar rahe hain to history list se bhi record hatayein
            if (parcel->currentStatus == "Delivered") {
                completedDeliveriesCount--;
                completedHistory.removeRecord(parcel->trackingId);
            }

            parcel->currentStatus = lastAction->oldStatus;

            // Agar parcel wapas queue wali state mein gaya hai to usay dubara queue/heap mein dalein
            if (lastAction->oldStatus == "Queued (Normal)") {
                normalDeliveryQueue.enqueue(parcel->trackingId);
            }
            else if (lastAction->oldStatus == "Queued (Urgent)") {
                urgentDeliveryHeap.insertRequest(parcel->trackingId, parcel->priorityLevel);
            }

            cout << "Undo Successful! Parcel " << parcel->trackingId
                << " status reverted from '" << lastAction->updatedStatus
                << "' back to '" << lastAction->oldStatus << "'.\n";
        }
        delete lastAction; // Pop kiye gaye UndoRecord ki memory free karein
    }

    // Option 9: Urgent Heap aur Normal Queue mein intezar karne wale parcels dikhata hai
    void handleDisplayPending() {
        cout << "\n=== PENDING DELIVERIES ===\n";
        cout << "1. Urgent Deliveries (Min-Heap Priority Order):\n";
        urgentDeliveryHeap.displayHeap();
        cout << "2. Normal Deliveries (FIFO Queue Order):\n";
        normalDeliveryQueue.displayQueue();
    }

    // Option 16: BST aur AVL Tree ki heights ka muqabla dikhata hai
    void handleCompareTrees() {
        cout << "\n=== BST vs AVL TREE PERFORMANCE COMPARISON ===\n";
        cout << "Total Indexed Parcels : " << parcelHash.getCount() << "\n";
        cout << "Standard BST Height   : " << bstParcelIndex.getHeight() << " (Grows linearly if IDs are sorted)\n";
        cout << "Balanced AVL Height   : " << avlParcelIndex.getHeight() << " (Self-balanced to O(log n))\n";
        cout << "\nSorted Tracking IDs (In-Order Traversal):\n";
        avlParcelIndex.displayInorder();
    }

    // Option 17: System ke tamam counters aur delivery history dikhata hai
    void handleDisplayStats() {
        cout << "\n=== SYSTEM STATISTICS ===\n";
        cout << "Total Registered Customers : " << customerRecords.getCount() << "\n";
        cout << "Total Registered Parcels   : " << parcelHash.getCount() << "\n";
        cout << "Pending Urgent Deliveries  : " << urgentDeliveryHeap.getSize() << "\n";
        cout << "Pending Normal Deliveries  : " << normalDeliveryQueue.getSize() << "\n";
        cout << "Completed Deliveries       : " << completedDeliveriesCount << "\n";
        completedHistory.displayHistory();
    }

    // Option 11: City Network dikhane aur naye shehar/sarak add karne ka sub-menu
    void handleNetworkMenu() {
        int subChoice;
        cout << "\n1. Display Network (Adjacency List & Matrix)\n2. Add New Location\n3. Add New Road\nEnter choice: ";
        cin >> subChoice;
        cin.ignore();

        if (subChoice == 1) {
            cityNetwork.displayNetwork();
        }
        else if (subChoice == 2) {
            string newLocation;
            cout << "Enter new location name: ";
            getline(cin, newLocation);
            if (cityNetwork.addLocation(newLocation)) {
                cout << "Location added successfully!\n";
            }
            else {
                cout << "Failed to add location (already exists or network is full).\n";
            }
        }
        else if (subChoice == 3) {
            string cityA, cityB;
            int distance;
            cout << "Enter First Location: ";
            getline(cin, cityA);
            cout << "Enter Second Location: ";
            getline(cin, cityB);
            cout << "Enter Road Distance (km): ";
            cin >> distance;

            if (cityNetwork.addRoad(cityA, cityB, distance)) {
                cout << "Road added successfully!\n";
            }
            else {
                cout << "Failed to add road (check location names or distance).\n";
            }
        }
        else {
            cout << "Invalid sub-menu choice.\n";
        }
    }

    // Main Menu Loop: User se choice le kar mutaliqa module chalata hai
    void startMenuLoop() {
        int userChoice;
        while (true) {
            cout << "\n=========================================\n";
            cout << "        ROUTEWISE DELIVERY SYSTEM        \n";
            cout << "=========================================\n";
            cout << "1.  Register Customer\n";
            cout << "2.  Register Parcel\n";
            cout << "3.  Search Parcel\n";
            cout << "4.  Add Normal Delivery Request\n";
            cout << "5.  Add Urgent Delivery Request\n";
            cout << "6.  Process Next Delivery\n";
            cout << "7.  Mark Parcel as Delivered\n";
            cout << "8.  Undo Last Operation\n";
            cout << "9.  Display Pending Deliveries\n";
            cout << "10. Display Parcel Records\n";
            cout << "11. Display / Edit City Network\n";
            cout << "12. BFS Network Traversal\n";
            cout << "13. DFS Network Traversal\n";
            cout << "14. Find Shortest Delivery Route\n";
            cout << "15. Generate Minimum Delivery Network\n";
            cout << "16. Compare BST and AVL Performance\n";
            cout << "17. Display System Statistics\n";
            cout << "18. Exit\n";
            cout << "=========================================\n";
            cout << "Enter choice: ";
            cin >> userChoice;

            // Agar user number ki jagah koi character enter kar de to infinite loop se bachein
            if (cin.fail()) {
                cin.clear();
                cin.ignore(10000, '\n');
                cout << "Invalid input. Please enter a valid menu number.\n";
                continue;
            }

            switch (userChoice) {
            case 1:
                handleRegisterCustomer();
                break;
            case 2:
                handleRegisterParcel();
                break;
            case 3:
                handleSearchParcel();
                break;
            case 4:
                handleAddNormalRequest();
                break;
            case 5:
                handleAddUrgentRequest();
                break;
            case 6:
                handleProcessNextDelivery();
                break;
            case 7:
                handleMarkDelivered();
                break;
            case 8:
                handleUndoLastOperation();
                break;
            case 9:
                handleDisplayPending();
                break;
            case 10:
                parcelHash.displayAllParcels();
                break;
            case 11:
                handleNetworkMenu();
                break;
            case 12: {
                cin.ignore();
                string startLoc, targetLoc;
                cout << "Enter Start Location (e.g., Warehouse): ";
                getline(cin, startLoc);
                cout << "Enter Target Location to check reachability (or press Enter to skip): ";
                getline(cin, targetLoc);
                cityNetwork.runBFS(startLoc, targetLoc);
                break;
            }
            case 13: {
                cin.ignore();
                string startLoc, targetLoc;
                cout << "Enter Start Location (e.g., Warehouse): ";
                getline(cin, startLoc);
                cout << "Enter Target Location to check reachability (or press Enter to skip): ";
                getline(cin, targetLoc);
                cityNetwork.runDFS(startLoc, targetLoc);
                break;
            }
            case 14: {
                cin.ignore();
                string srcLoc, destLoc;
                cout << "Enter Source Location: ";
                getline(cin, srcLoc);
                cout << "Enter Destination Location: ";
                getline(cin, destLoc);
                cityNetwork.findShortestPath(srcLoc, destLoc);
                break;
            }
            case 15:
                cityNetwork.generateMinimumNetwork();
                break;
            case 16:
                handleCompareTrees();
                break;
            case 17:
                handleDisplayStats();
                break;
            case 18:
                cout << "Exiting RouteWise. Releasing dynamic memory... Goodbye!\n";
                return; // Program khatam hone par tamam destructors khud call ho jayenge
            default:
                cout << "Invalid choice! Please enter a number from 1 to 18.\n";
                break;
            }
        }
    }
};

// Program execution yahan se shuru hoti hai
int main() {
    RouteWiseSystem app;
    app.startMenuLoop();
    return 0;
}
