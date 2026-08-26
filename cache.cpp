/*****************************************
** File: cache.cpp
** Project: CMSC 341 Project 4, Fall 2025
** Author: Pavan Bahra
** Section: 07
** Email: pbahra1@umbc.edu
***********************************************/
#include "cache.h"

//This initializes THE hash table with given size, hash function and probing policy
Cache::Cache(int size, hash_fn hash, prob_t probing){
    //Validates and sets tje table size to a prime number
    if (size < MINPRIME) {
        m_currentCap = MINPRIME;
    } else if (size > MAXPRIME) {
        m_currentCap = MAXPRIME;
    } else if (!isPrime(size)) {
        m_currentCap = findNextPrime(size);
    } else {
        m_currentCap = size;
    }
    
    // Sets the hash function and probing policy
    m_hash = hash;
    m_currProbing = probing;
    m_newPolicy = probing;
    
    // Allocates the memory for current table
    m_currentTable = new Person*[m_currentCap];
    for (int i = 0; i < m_currentCap; i++) {
        m_currentTable[i] = nullptr;
    }
    
    // Initializes the current table counters
    m_currentSize = 0;
    m_currNumDeleted = 0;
    
    // Initializes old table to nullptr
    m_oldTable = nullptr;
    m_oldCap = 0;
    m_oldSize = 0;
    m_oldNumDeleted = 0;
    m_oldProbing = probing;
    
    // Initializes transfer index
    m_transferIndex = 0;
}

// Deallocates all memory for both hash tables
Cache::~Cache(){
    // Deletes all the Person objects and array in current table
    if (m_currentTable != nullptr) {
        for (int i = 0; i < m_currentCap; i++) {
            if (m_currentTable[i] != nullptr) {
                delete m_currentTable[i];
            }
        }
        delete[] m_currentTable;
    }
    
    // Deletes all the person objects and arrays in the old table
    if (m_oldTable != nullptr) {
        for (int i = 0; i < m_oldCap; i++) {
            if (m_oldTable[i] != nullptr) {
                delete m_oldTable[i];
            }
        }
        delete[] m_oldTable;
    }
}

// Stores the new collision handling policy for next rehash
void Cache::changeProbPolicy(prob_t policy){
    // Stores the new policy for next rehash
    m_newPolicy = policy;
}

//Calculate and return the load factor of the current table
float Cache::lambda() const {
    // Returns the load factor such as  the occupied buckets and capacity
    if (m_currentCap == 0) {
        return 0.0;
    }
    return (float)m_currentSize / (float)m_currentCap;
}

// calculates and returns the deleted ratio of the current table
float Cache::deletedRatio() const {
    // return deleted ratio such as deleted buckets wiyh the occupied buckets
    if (m_currentSize == 0) {
        return 0.0;
    }
    return (float)m_currNumDeleted / (float)m_currentSize;
}

// calculates the probe index based on probing type and iteration number
int Cache::getProbeIndex(unsigned int hashValue, int i, int capacity, prob_t probing) const {
    // This also calculates probe index based on probing type
    int index = 0;
    
    if (probing == LINEAR) {
        // Linear probing which is the hash + i divisbile by capacity
        index = ((hashValue % capacity) + i) % capacity;
    } else if (probing == QUADRATIC) {
        // Quadratic probing which is hash + i^2 % capacity
        index = ((hashValue % capacity) + (i * i)) % capacity;
    } else if (probing == DOUBLEHASH) {
        // Double hash by doing (hash + i * (11 - hash % 11)) % capacity
        index = ((hashValue % capacity) + i * (11 - (hashValue % 11))) % capacity;
    }
    
    return index;
}

// Finds the index of a person in the specified table using appropriate probing
int Cache::findIndex(string key, int id, Person** table, int capacity, prob_t probing) const {
    //Finds tne index of person with given key and id in specified table
    unsigned int hashValue = m_hash(key);
    
    // Probe until we find the person or an empty slot
    for (int i = 0; i < capacity; i++) {
        int index = getProbeIndex(hashValue, i, capacity, probing);
        
        // emptys slot means person not in table
        if (table[index] == nullptr) {
            return -1;
        }
        
        // Check if this is the person that we are looking for
        if (table[index]->getKey() == key && table[index]->getID() == id) {
            return index;
        }
    }
    
    // Checks the entire table and returns if a person is not found
    return -1;
}

//Inserts a person into the hash table
bool Cache::insert(Person person){
    // Validates ID is in range
    if (person.getID() < MINID || person.getID() > MAXID) {
        return false;
    }
    
    //Check if at MAXPRIME and would trigger rehash
    if (m_currentCap == MAXPRIME) {
        // Calculates what load factor would be after insertion
        float futureLoadFactor = (float)(m_currentSize + 1) / (float)m_currentCap;
        if (futureLoadFactor > 0.5) {
            return false;
        }
    }
    
    // Check for any duplicates in current table
    unsigned int hashValue = m_hash(person.getKey());
    int insertIndex = -1;
    bool duplicateFound = false;
    
    for (int i = 0; i < m_currentCap; i++) {
        int index = getProbeIndex(hashValue, i, m_currentCap, m_currProbing);
        
        // Will return if a empty slot isfound
        if (m_currentTable[index] == nullptr) {
            if (insertIndex == -1) {
                insertIndex = index;
            }
            break;
        }
        
        // Deleted slot which can be used for insertion
        if (m_currentTable[index]->getUsed() == false) {
            if (insertIndex == -1) {
                insertIndex = index;
            }
        } else {
            // Live entry checkd for duplicate
            if (m_currentTable[index]->getKey() == person.getKey() && 
                m_currentTable[index]->getID() == person.getID()) {
                duplicateFound = true;
                break;
            }
        }
    }
    
    // Checkd for duplicate in old table if it exists
    if (!duplicateFound && m_oldTable != nullptr) {
        int oldIndex = findIndex(person.getKey(), person.getID(), m_oldTable, m_oldCap, m_oldProbing);
        if (oldIndex != -1 && m_oldTable[oldIndex]->getUsed() == true) {
            duplicateFound = true;
        }
    }
    
    // Rejectd if duplicate found
    if (duplicateFound) {
        return false;
    }
    
    //No valid insertion index found
    if (insertIndex == -1) {
        return false;
    }
    
    // Insert the person
    if (m_currentTable[insertIndex] == nullptr) {
        // Empty slot which create new Person
        m_currentTable[insertIndex] = new Person(person.getKey(), person.getID(), true);
        m_currentSize++;
    } else {
        // Deleted slot which reusess it
        m_currentTable[insertIndex]->setKey(person.getKey());
        m_currentTable[insertIndex]->setID(person.getID());
        m_currentTable[insertIndex]->setUsed(true);
        m_currNumDeleted--;
    }
    
    // Checks if rehash needed and trigger if necessary
    if (lambda() > 0.5) {
        rehash();
    }
    
    // Transfer 25% of the old table if rehashing in progress
    if (m_oldTable != nullptr) {
        transferData();
    }
    
    return true;
}

// Remove a person from the hash table using lazy deletion
bool Cache::remove(Person person){
    bool removed = false;
    
    // Try to find and remove from current table
    int index = findIndex(person.getKey(), person.getID(), m_currentTable, m_currentCap, m_currProbing);
    
    if (index != -1 && m_currentTable[index]->getUsed() == true) {
        // Mark as deleted
        m_currentTable[index]->setUsed(false);
        m_currNumDeleted++;
        removed = true;
        
        // Check if rehash needed
        if (deletedRatio() > 0.8) {
            rehash();
        }
    }
    
    // Try to find and remove from old table if not found in current
    if (!removed && m_oldTable != nullptr) {
        int oldIndex = findIndex(person.getKey(), person.getID(), m_oldTable, m_oldCap, m_oldProbing);
        
        if (oldIndex != -1 && m_oldTable[oldIndex]->getUsed() == true) {
            // Mark as deleted
            m_oldTable[oldIndex]->setUsed(false);
            m_oldNumDeleted++;
            removed = true;
            
            // Check if rehash needed (shouldn't happen from old table but check anyway)
            if (deletedRatio() > 0.8) {
                rehash();
            }
        }
    }
    
    // Transfer 25% of old table if rehashing in progress (even if remove failed)
    if (m_oldTable != nullptr) {
        transferData();
    }
    
    return removed;
}

//Retrieve a person from the hash table by key and ID
const Person Cache::getPerson(string key, int id) const {
    //Search in current table
    int index = findIndex(key, id, m_currentTable, m_currentCap, m_currProbing);
    
    if (index != -1 && m_currentTable[index]->getUsed() == true) {
        return *(m_currentTable[index]);
    }
    
    // Searches in old table if it exists
    if (m_oldTable != nullptr) {
        int oldIndex = findIndex(key, id, m_oldTable, m_oldCap, m_oldProbing);
        
        if (oldIndex != -1 && m_oldTable[oldIndex]->getUsed() == true) {
            return *(m_oldTable[oldIndex]);
        }
    }
    
    // Return emptyy Person if not found
    return Person("", 0, false);
}

// Updatesthe ID of an existing person in the hash table
bool Cache::updateID(Person person, int ID){
    //Validates the new ID is in range
    if (ID < MINID || ID > MAXID) {
        return false;
    }
    
    //Searches in current table
    int index = findIndex(person.getKey(), person.getID(), m_currentTable, m_currentCap, m_currProbing);
    
    if (index != -1 && m_currentTable[index]->getUsed() == true) {
        m_currentTable[index]->setID(ID);
        return true;
    }
    
    // Serches in old table if it exists
    if (m_oldTable != nullptr) {
        int oldIndex = findIndex(person.getKey(), person.getID(), m_oldTable, m_oldCap, m_oldProbing);
        
        if (oldIndex != -1 && m_oldTable[oldIndex]->getUsed() == true) {
            m_oldTable[oldIndex]->setID(ID);
            return true;
        }
    }
    
    return false;
}

// Initiates rehashing process by creating new table and starting transfer
void Cache::rehash(){
    // Don't rehash if already in progress
    if (m_oldTable != nullptr) {
        return;
    }
    
    // Calculates the new table size smallest prime > 4 * 
    int liveData = m_currentSize - m_currNumDeleted;
    int newSize = findNextPrime(liveData * 4);
    
    // Moves the current table to old table
    m_oldTable = m_currentTable;
    m_oldCap = m_currentCap;
    m_oldSize = m_currentSize;
    m_oldNumDeleted = m_currNumDeleted;
    m_oldProbing = m_currProbing;
    
    //create new current table with new policy
    m_currentCap = newSize;
    m_currentTable = new Person*[m_currentCap];
    for (int i = 0; i < m_currentCap; i++) {
        m_currentTable[i] = nullptr;
    }
    m_currentSize = 0;
    m_currNumDeleted = 0;
    m_currProbing = m_newPolicy;
    
    //Reset transfer index
    m_transferIndex = 0;
    
    //Transfer first 25%
    transferData();
}

// Transfer 25% of old table to new table incrementally
void Cache::transferData(){
    if (m_oldTable == nullptr) {
        return;
    }
    
    // Calculate 25% of old table
    int transferAmount = m_oldCap / 4;
    
    //Calculate how many transfers have been done
    int transfersDone = m_transferIndex / transferAmount;
    
    //On 4th transfer, transfer remaining entries
    int endIndex = 0;
    if (transfersDone >= 3) {
        endIndex = m_oldCap;
    } else {
        endIndex = m_transferIndex + transferAmount;
        if (endIndex > m_oldCap) {
            endIndex = m_oldCap;
        }
    }
    
    // Transfer live data from old table
    for (int i = m_transferIndex; i < endIndex; i++) {
        if (m_oldTable[i] != nullptr && m_oldTable[i]->getUsed() == true) {
            // Finds the insertion spot in new table
            unsigned int hashValue = m_hash(m_oldTable[i]->getKey());
            
            for (int j = 0; j < m_currentCap; j++) {
                int index = getProbeIndex(hashValue, j, m_currentCap, m_currProbing);
                
                if (m_currentTable[index] == nullptr) {
                    // Insert into new table
                    m_currentTable[index] = new Person(m_oldTable[i]->getKey(), 
                                                       m_oldTable[i]->getID(), 
                                                       true);
                    m_currentSize++;
                    break;
                }
            }
        }
    }
    
    // Updates transfer index
    m_transferIndex = endIndex;
    
    //If transfer complete, delete old table
    if (m_transferIndex >= m_oldCap) {
        for (int i = 0; i < m_oldCap; i++) {
            if (m_oldTable[i] != nullptr) {
                delete m_oldTable[i];
            }
        }
        delete[] m_oldTable;
        m_oldTable = nullptr;
        m_oldCap = 0;
        m_oldSize = 0;
        m_oldNumDeleted = 0;
        m_transferIndex = 0;
    }
}

// Dump the contents of both hash tables for debugging
void Cache::dump() const {
    cout << "Dump for the current table: " << endl;
    if (m_currentTable != nullptr)
        for (int i = 0; i < m_currentCap; i++) {
            cout << "[" << i << "] : " << m_currentTable[i] << endl;
        }
    cout << "Dump for the old table: " << endl;
    if (m_oldTable != nullptr)
        for (int i = 0; i < m_oldCap; i++) {
            cout << "[" << i << "] : " << m_oldTable[i] << endl;
        }
}

// Check if a number is prime
bool Cache::isPrime(int number){
    bool result = true;
    for (int i = 2; i <= number / 2; ++i) {
        if (number % i == 0) {
            result = false;
            break;
        }
    }
    return result;
}

// Find the smallest prime number greater than current
int Cache::findNextPrime(int current){
    // We always stay within the range [MINPRIME-MAXPRIME]
    // The smallest prime starts at MINPRIME
    if (current < MINPRIME) current = MINPRIME-1;
    for (int i=current; i<MAXPRIME; i++) { 
        for (int j=2; j*j<=i; j++) {
            if (i % j == 0) 
                break;
            else if (j+1 > sqrt(i) && i != current) {
                return i;
            }
        }
    }
    // If a user tries to go over MAXPRIME
    return MAXPRIME;
}