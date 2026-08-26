/*****************************************
** File: mytest.cpp
** Project: CMSC 341 Project 4, Fall 2025
** Author: Pavan Bahra
** Section: 07
** Email: pbahra1@umbc.edu
***********************************************/
#include "cache.h"
#include <math.h>
#include <algorithm>
#include <random>
#include <vector>
using namespace std;

// Constants for search strings
const int MINSEARCH = 0;
const int MAXSEARCH = 7;
string searchStr[MAXSEARCH+1]={"c++","python","java","scheme","prolog","c#","c","js"};

enum RANDOM {UNIFORMINT, UNIFORMREAL, NORMAL, SHUFFLE};

// Hash function declaration (MUST come before Tester class)
unsigned int hashCode(const string str);

class Random {
public:
    Random(){}
    Random(int min, int max, RANDOM type=UNIFORMINT, int mean=50, int stdev=20) : m_min(min), m_max(max), m_type(type)
    {
        if (type == NORMAL){
            m_generator = mt19937(m_device());
            m_normdist = normal_distribution<>(mean,stdev);
        }
        else if (type == UNIFORMINT) {
            m_generator = mt19937(10);
            m_unidist = uniform_int_distribution<>(min,max);
        }
        else if (type == UNIFORMREAL) {
            m_generator = mt19937(10);
            m_uniReal = uniform_real_distribution<double>((double)min,(double)max);
        }
        else {
            m_generator = mt19937(m_device());
        }
    }
    void setSeed(int seedNum){
        m_generator = mt19937(seedNum);
    }
    void init(int min, int max){
        m_min = min;
        m_max = max;
        m_type = UNIFORMINT;
        m_generator = mt19937(10);
        m_unidist = uniform_int_distribution<>(min,max);
    }
    void getShuffle(vector<int> & array){
        for (int i = m_min; i<=m_max; i++){
            array.push_back(i);
        }
        shuffle(array.begin(),array.end(),m_generator);
    }
    void getShuffle(int array[]){
        vector<int> temp;
        for (int i = m_min; i<=m_max; i++){
            temp.push_back(i);
        }
        shuffle(temp.begin(), temp.end(), m_generator);
        vector<int>::iterator it;
        int i = 0;
        for (it=temp.begin(); it != temp.end(); it++){
            array[i] = *it;
            i++;
        }
    }
    int getRandNum(){
        int result = 0;
        if(m_type == NORMAL){
            result = m_min - 1;
            while(result < m_min || result > m_max)
                result = m_normdist(m_generator);
        }
        else if (m_type == UNIFORMINT){
            result = m_unidist(m_generator);
        }
        return result;
    }
    double getRealRandNum(){
        double result = m_uniReal(m_generator);
        result = floor(result*100.0)/100.0;
        return result;
    }
    string getRandString(int size){
        string output = "";
        for (int i=0;i<size;i++){
            output = output + (char)getRandNum();
        }
        return output;
    }
    int getMin(){return m_min;}
    int getMax(){return m_max;}
    private:
    int m_min;
    int m_max;
    RANDOM m_type;
    random_device m_device;
    mt19937 m_generator;
    normal_distribution<> m_normdist;
    uniform_int_distribution<> m_unidist;
    uniform_real_distribution<double> m_uniReal;
};

class Tester{
    public:
    
    // Tests the normal insertion with non-colliding keys
    bool testInsertNonColliding();
    
    // Test the insertion with colliding keys
    bool testInsertColliding();
    
    //Test to find operation for error case (person doesn't exist)
    bool testFindError();
    
    // Test to find operation with non-colliding keys
    bool testFindNonColliding();
    
    // Test to find operation with colliding keys
    bool testFindColliding();
    
    // Test remove operation with non-colliding keys
    bool testRemoveNonColliding();
    
    // Test remove operation with colliding keys
    bool testRemoveColliding();
    
    // Test that rehashing is triggered after insertions
    bool testRehashTriggerInsert();
    
    // Test that the rehash completes after load factor trigger
    bool testRehashCompletionLoadFactor();
    
    //Test that rehashing is triggered after deletions
    bool testRehashTriggerDelete();
    
    // Test that the rehash completes after delete ratio trigger
    bool testRehashCompletionDeleteRatio();
    
    // Test tje updateID function
    bool testUpdateID();
    
    // Tests the changeProbPolicy function
    bool testChangeProbPolicy();
    
    // Test insert with invalid ID
    bool testInsertInvalidID();
    
    // Test thar the insert duplicate rejection
    bool testInsertDuplicate();
};

// Test normal insertion with non-colliding keys
bool Tester::testInsertNonColliding(){
    Cache cache(MINPRIME, hashCode, QUADRATIC);
    vector<Person> dataList;
    vector<int> expectedIndices;
    
    //insert non-colliding persons
    int numInserted = 0;
    int attempts = 0;
    Random RndID(MINID, MAXID);
    
    while (numInserted < 50 && attempts < 1000) {
        // Generatesunique key using to_string
        string uniqueKey = "key" + to_string(attempts);
        Person temp(uniqueKey, MINID + attempts, true);
        
        //calculates expected index
        unsigned int hashValue = hashCode(temp.getKey());
        int expectedIndex = hashValue % MINPRIME;
        
        // Check if slot is empty 
        if (cache.m_currentTable[expectedIndex] == nullptr) {
            if (cache.insert(temp)) {
                dataList.push_back(temp);
                expectedIndices.push_back(expectedIndex);
                numInserted++;
            }
        }
        attempts++;
    }
    
    //check all were inserted at correct indices
    bool correctIndices = true;
    for (int i = 0; i < (int)dataList.size(); i++) {
        if (cache.m_currentTable[expectedIndices[i]] == nullptr ||
            cache.m_currentTable[expectedIndices[i]]->getKey() != dataList[i].getKey() ||
            cache.m_currentTable[expectedIndices[i]]->getID() != dataList[i].getID()) {
            correctIndices = false;
            break;
        }
    }
    
    // Checks that size is correct
    bool sizeCorrect = (cache.m_currentSize == numInserted);
    
    return (correctIndices && sizeCorrect && numInserted == 50);
}

//Tests insertion with colliding keys
bool Tester::testInsertColliding(){
    Random RndID(MINID, MAXID);
    Cache cache(MINPRIME, hashCode, QUADRATIC);
    vector<Person> dataList;
    
    // Insert 50 persons and it will have collisions
    for (int i = 0; i < 50; i++) {
        Person temp(searchStr[i % (MAXSEARCH+1)], RndID.getRandNum(), true);
        if (cache.insert(temp)) {
            dataList.push_back(temp);
        }
    }
    
    // Verify all were inserted
    bool allInserted = true;
    for (int i = 0; i < (int)dataList.size(); i++) {
        Person retrieved = cache.getPerson(dataList[i].getKey(), dataList[i].getID());
        if (retrieved.getKey().empty() || retrieved.getID() != dataList[i].getID()) {
            allInserted = false;
            break;
        }
    }
    
    return allInserted;
}

// Tests to  find the operation for error case 
bool Tester::testFindError(){
    Cache cache(MINPRIME, hashCode, QUADRATIC);
    
    // Trys to find the person that doesn't exist
    Person retrieved = cache.getPerson("nonexistent", 999999);
    
    return retrieved.getKey().empty();
}

//Test find operation with non-colliding keys
bool Tester::testFindNonColliding(){
    Random RndID(MINID, MAXID);
    Cache cache(MINPRIME, hashCode, LINEAR);
    vector<Person> dataList;
    
    // insert several non-colliding persons
    for (int i = 0; i < 20; i++) {
        Person temp(searchStr[i % (MAXSEARCH+1)], MINID + i, true);
        if (cache.insert(temp)) {
            dataList.push_back(temp);
        }
    }
    
    // try to find each one
    bool allFound = true;
    for (int i = 0; i < (int)dataList.size(); i++) {
        Person retrieved = cache.getPerson(dataList[i].getKey(), dataList[i].getID());
        if (retrieved.getKey() != dataList[i].getKey() || retrieved.getID() != dataList[i].getID()) {
            allFound = false;
            break;
        }
    }
    
    return allFound;
}

// Tests to find the operation with colliding keys
bool Tester::testFindColliding(){
    Random RndID(MINID, MAXID);
    Cache cache(MINPRIME, hashCode, DOUBLEHASH);
    vector<Person> dataList;
    
    // Insert many persons with same keys 
    for (int i = 0; i < 50; i++) {
        Person temp("python", MINID + i, true);
        if (cache.insert(temp)) {
            dataList.push_back(temp);
        }
    }
    
    // try to findeach one
    bool allFound = true;
    for (int i = 0; i < (int)dataList.size(); i++) {
        Person retrieved = cache.getPerson(dataList[i].getKey(), dataList[i].getID());
        if (retrieved.getKey() != dataList[i].getKey() || retrieved.getID() != dataList[i].getID()) {
            allFound = false;
            break;
        }
    }
    
    return allFound;
}

// Test toremove operation with the non colliding keys
bool Tester::testRemoveNonColliding(){
    Random RndID(MINID, MAXID);
    Cache cache(MINPRIME, hashCode, QUADRATIC);
    vector<Person> dataList;
    
    // Inserts several persons
    for (int i = 0; i < 20; i++) {
        Person temp(searchStr[i % (MAXSEARCH+1)], MINID + i, true);
        if (cache.insert(temp)) {
            dataList.push_back(temp);
        }
    }
    
    // Remove the first 5
    bool allRemoved = true;
    for (int i = 0; i < 5; i++) {
        if (!cache.remove(dataList[i])) {
            allRemoved = false;
            break;
        }
    }
    
    //Verify removed persons return empty
    bool removedCorrectly = true;
    for (int i = 0; i < 5; i++) {
        Person retrieved = cache.getPerson(dataList[i].getKey(), dataList[i].getID());
        if (!retrieved.getKey().empty()) {
            removedCorrectly = false;
            break;
        }
    }
    
    //verify remaining persons still exist
    bool remainingExist = true;
    for (int i = 5; i < (int)dataList.size(); i++) {
        Person retrieved = cache.getPerson(dataList[i].getKey(), dataList[i].getID());
        if (retrieved.getKey().empty()) {
            remainingExist = false;
            break;
        }
    }
    
    return (allRemoved && removedCorrectly && remainingExist);
}

// Test to remove operation with colliding keys
bool Tester::testRemoveColliding(){
    Cache cache(MINPRIME, hashCode, DOUBLEHASH);
    vector<Person> dataList;
    
    //Insert many persons with same key
    for (int i = 0; i < 30; i++) {
        Person temp("java", MINID + i, true);
        if (cache.insert(temp)) {
            dataList.push_back(temp);
        }
    }
    
    // Remove the first 10now
    bool allRemoved = true;
    for (int i = 0; i < 10; i++) {
        if (!cache.remove(dataList[i])) {
            allRemoved = false;
            break;
        }
    }
    
    // Verify that the 10 return people would be empty
    bool removedCorrectly = true;
    for (int i = 0; i < 10; i++) {
        Person retrieved = cache.getPerson(dataList[i].getKey(), dataList[i].getID());
        if (!retrieved.getKey().empty()) {
            removedCorrectly = false;
            break;
        }
    }
    
    //Verify remaining persons still exist
    bool remainingExist = true;
    for (int i = 10; i < (int)dataList.size(); i++) {
        Person retrieved = cache.getPerson(dataList[i].getKey(), dataList[i].getID());
        if (retrieved.getKey().empty()) {
            remainingExist = false;
            break;
        }
    }
    
    return (allRemoved && removedCorrectly && remainingExist);
}

// Test that rehashing iis triggered after insertions
bool Tester::testRehashTriggerInsert(){
    Random RndID(MINID, MAXID);
    Cache cache(MINPRIME, hashCode, QUADRATIC);
    
    int initialCapacity = cache.m_currentCap;
    
    // Insert enough to trigger rehash 
    int numToInsert = (MINPRIME / 2) + 5;
    for (int i = 0; i < numToInsert; i++) {
        Person temp(searchStr[i % (MAXSEARCH+1)], MINID + i, true);
        cache.insert(temp);
    }
    
    // Check if the rehash happened 
    return (cache.m_currentCap > initialCapacity);
}

// Test thatrehash completes after load factor trigger
bool Tester::testRehashCompletionLoadFactor(){
    Random RndID(MINID, MAXID);
    Cache cache(MINPRIME, hashCode, LINEAR);
    vector<Person> dataList;
    
    // Insert enough to the trigger rehash
    int numToInsert = (MINPRIME / 2) + 5;
    for (int i = 0; i < numToInsert; i++) {
        Person temp(searchStr[i % (MAXSEARCH+1)], MINID + i, true);
        if (cache.insert(temp)) {
            dataList.push_back(temp);
        }
    }
    
    // Continueinserting to complete transfer
    for (int i = 0; i < 10; i++) {
        Person temp(searchStr[i % (MAXSEARCH+1)], MAXID - i, true);
        cache.insert(temp);
    }
    
    //Check if old table is gone 
    bool transferComplete = (cache.m_oldTable == nullptr);
    
    // Verify all the original data still exists
    bool allDataExists = true;
    for (int i = 0; i < (int)dataList.size(); i++) {
        Person retrieved = cache.getPerson(dataList[i].getKey(), dataList[i].getID());
        if (retrieved.getKey().empty()) {
            allDataExists = false;
            break;
        }
    }
    
    return (transferComplete && allDataExists);
}

//Test that rehashing is triggered after deletions
bool Tester::testRehashTriggerDelete(){
    Random RndID(MINID, MAXID);
    Cache cache(MINPRIME, hashCode, DOUBLEHASH);
    vector<Person> dataList;
    
    // insert a new 50 persons
    for (int i = 0; i < 50; i++) {
        Person temp(searchStr[i % (MAXSEARCH+1)], MINID + i, true);
        if (cache.insert(temp)) {
            dataList.push_back(temp);
        }
    }
    
    int capacityBeforeDelete = cache.m_currentCap;
    bool rehashDetected = false;
    
    //Delete enough to trigger rehash
    int numToDelete = (int)(dataList.size() * 0.85);
    
    for (int i = 0; i < numToDelete; i++) {
        cache.remove(dataList[i]);
        
        // Check if capacity changed or if the old table appeared
        if (cache.m_currentCap != capacityBeforeDelete || cache.m_oldTable != nullptr) {
            rehashDetected = true;
        }
    }
    
    // Check if thecapacity is different now 
    if (cache.m_currentCap != capacityBeforeDelete) {
        rehashDetected = true;
    }
    
    return rehashDetected;
}

// Test that the rehash completes after delete ratio trigger
bool Tester::testRehashCompletionDeleteRatio(){
    Random RndID(MINID, MAXID);
    Cache cache(MINPRIME, hashCode, QUADRATIC);
    vector<Person> dataList;
    
    // Insert 50 persons again
    for (int i = 0; i < 50; i++) {
        Person temp(searchStr[i % (MAXSEARCH+1)], MINID + i, true);
        if (cache.insert(temp)) {
            dataList.push_back(temp);
        }
    }
    
    // Deleteenough to trigger rehash
    int numToDelete = (int)(dataList.size() * 0.85);
    for (int i = 0; i < numToDelete; i++) {
        cache.remove(dataList[i]);
    }
    
    // Continue operations to complete transfer
    for (int i = 0; i < 10; i++) {
        Person temp(searchStr[i % (MAXSEARCH+1)], MAXID - i, true);
        cache.insert(temp);
    }
    
    // Check if old table is gone
    bool transferComplete = (cache.m_oldTable == nullptr);
    
    //Verify remaining data still exists
    bool remainingDataExists = true;
    for (int i = numToDelete; i < (int)dataList.size(); i++) {
        Person retrieved = cache.getPerson(dataList[i].getKey(), dataList[i].getID());
        if (retrieved.getKey().empty()) {
            remainingDataExists = false;
            break;
        }
    }
    
    return (transferComplete && remainingDataExists);
}

// Test updateID function
bool Tester::testUpdateID(){
    Cache cache(MINPRIME, hashCode, QUADRATIC);
    
    // Insert a person
    Person original("python", 123456, true);
    cache.insert(original);
    
    // Update their ID
    int newID = 654321;
    bool updateSuccess = cache.updateID(original, newID);
    
    //Verify update succeeded
    if (!updateSuccess) {
        return false;
    }
    
    // verify old ID no longer finds the person
    Person oldSearch = cache.getPerson("python", 123456);
    if (!oldSearch.getKey().empty()) {
        return false;
    }
    
    // Verify that the new ID finds the person
    Person newSearch = cache.getPerson("python", 654321);
    if (newSearch.getKey().empty() || newSearch.getID() != newID) {
        return false;
    }
    
    return true;
}

//Test changeProbPolicy function
bool Tester::testChangeProbPolicy(){
    Cache cache(MINPRIME, hashCode, LINEAR);
    
    //change policy to QUADRATIC
    cache.changeProbPolicy(QUADRATIC);
    
    // Verify the new policy is stored
    if (cache.m_newPolicy != QUADRATIC) {
        return false;
    }
    
    // Current tableshould still use LINEAR
    if (cache.m_currProbing != LINEAR) {
        return false;
    }
    
    // insert enough to trigger rehash
    Random RndID(MINID, MAXID);
    int numToInsert = (MINPRIME / 2) + 5;
    for (int i = 0; i < numToInsert; i++) {
        Person temp(searchStr[i % (MAXSEARCH+1)], MINID + i, true);
        cache.insert(temp);
    }
    
    // after the rehash new table should use QUADRATIC
    if (cache.m_currProbing != QUADRATIC) {
        return false;
    }
    
    return true;
}

// test insert with invalid ID
bool Tester::testInsertInvalidID(){
    Cache cache(MINPRIME, hashCode, QUADRATIC);
    
    //Try to insert with ID below MINID
    Person tooLow("python", MINID - 1, true);
    bool result1 = cache.insert(tooLow);
    
    // Try to theinsert with ID above MAXID
    Person tooHigh("java", MAXID + 1, true);
    bool result2 = cache.insert(tooHigh);
    
    // Both should fail
    return (!result1 && !result2);
}

// Test insert duplicate rejection
bool Tester::testInsertDuplicate(){
    Cache cache(MINPRIME, hashCode, QUADRATIC);
    
    //Insert a person
    Person original("python", 123456, true);
    bool firstInsert = cache.insert(original);
    
    //try to insert duplicate
    Person duplicate("python", 123456, true);
    bool secondInsert = cache.insert(duplicate);
    
    //First should pass and second should fail
    if (!firstInsert || secondInsert) {
        return false;
    }
    
    //Verifythat only one exists in the table
    int count = 0;
    for (int i = 0; i < cache.m_currentCap; i++) {
        if (cache.m_currentTable[i] != nullptr && 
            cache.m_currentTable[i]->getUsed() &&
            cache.m_currentTable[i]->getKey() == "python" &&
            cache.m_currentTable[i]->getID() == 123456) {
            count++;
        }
    }
    
    return (count == 1);
}

//hash function implementation
unsigned int hashCode(const string str) {
    unsigned int val = 0;
    const unsigned int thirtyThree = 33;
    for (int i = 0; i < (int)(str.length()); i++)
       val = val * thirtyThree + str[i];
    return val;
}

// Main function to run all tests
int main(){
    Tester tester;
    int passed = 0;
    int total = 15;
    
    // Run all Cache class tests which is 15
    cout << "Running Cache class tests..." << endl;
    cout << "================================" << endl;
    
    if (tester.testInsertNonColliding()) {
        cout << "testInsertNonColliding: PASSED" << endl;
        passed++;
    } else {
        cout << "testInsertNonColliding: FAILED" << endl;
    }
    
    if (tester.testInsertColliding()) {
        cout << "testInsertColliding: PASSED" << endl;
        passed++;
    } else {
        cout << "testInsertColliding: FAILED" << endl;
    }
    
    if (tester.testFindError()) {
        cout << "testFindError: PASSED" << endl;
        passed++;
    } else {
        cout << "testFindError: FAILED" << endl;
    }
    
    if (tester.testFindNonColliding()) {
        cout << "testFindNonColliding: PASSED" << endl;
        passed++;
    } else {
        cout << "testFindNonColliding: FAILED" << endl;
    }
    
    if (tester.testFindColliding()) {
        cout << "testFindColliding: PASSED" << endl;
        passed++;
    } else {
        cout << "testFindColliding: FAILED" << endl;
    }
    
    if (tester.testRemoveNonColliding()) {
        cout << "testRemoveNonColliding: PASSED" << endl;
        passed++;
    } else {
        cout << "testRemoveNonColliding: FAILED" << endl;
    }
    
    if (tester.testRemoveColliding()) {
        cout << "testRemoveColliding: PASSED" << endl;
        passed++;
    } else {
        cout << "testRemoveColliding: FAILED" << endl;
    }
    
    if (tester.testRehashTriggerInsert()) {
        cout << "testRehashTriggerInsert: PASSED" << endl;
        passed++;
    } else {
        cout << "testRehashTriggerInsert: FAILED" << endl;
    }
    
    if (tester.testRehashCompletionLoadFactor()) {
        cout << "testRehashCompletionLoadFactor: PASSED" << endl;
        passed++;
    } else {
        cout << "testRehashCompletionLoadFactor: FAILED" << endl;
    }
    
    if (tester.testRehashTriggerDelete()) {
        cout << "testRehashTriggerDelete: PASSED" << endl;
        passed++;
    } else {
        cout << "testRehashTriggerDelete: FAILED" << endl;
    }
    
    if (tester.testRehashCompletionDeleteRatio()) {
        cout << "testRehashCompletionDeleteRatio: PASSED" << endl;
        passed++;
    } else {
        cout << "testRehashCompletionDeleteRatio: FAILED" << endl;
    }
    
    if (tester.testUpdateID()) {
        cout << "testUpdateID: PASSED" << endl;
        passed++;
    } else {
        cout << "testUpdateID: FAILED" << endl;
    }
    
    if (tester.testChangeProbPolicy()) {
        cout << "testChangeProbPolicy: PASSED" << endl;
        passed++;
    } else {
        cout << "testChangeProbPolicy: FAILED" << endl;
    }
    
    if (tester.testInsertInvalidID()) {
        cout << "testInsertInvalidID: PASSED" << endl;
        passed++;
    } else {
        cout << "testInsertInvalidID: FAILED" << endl;
    }
    
    if (tester.testInsertDuplicate()) {
        cout << "testInsertDuplicate: PASSED" << endl;
        passed++;
    } else {
        cout << "testInsertDuplicate: FAILED" << endl;
    }
    
    cout << "================================" << endl;
    cout << "Tests passed: " << passed << "/" << total << endl;
    
    return 0;
}