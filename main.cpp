/**
 * @file        main.cpp
 * @brief       test program for testing smart pointer implementation
 */

#include <iostream>
#include <thread>
#include "smrtptrs.hpp"

struct Thing {
    const char* message = "Hello there my name is dave and I like to eat fish";
    ~Thing() { std::cout << "Oh No! I died!\n"; }
};

void doWork(SmartPointer<Thing> myThing)
{
    using namespace std::chrono_literals;

    std::cout << "Thread " << std::this_thread::get_id() << '\n';
    std::cout << myThing->message << '\n';
    std::cout << myThing;
    std::this_thread::sleep_for(2000ms);
}

int main() {
    std::cout << "Hello there!" << '\n';
    std::cout << "Size of SmartPointer: " << sizeof(SmartPointer<int>) << std::endl;

    Thing* pThing = new Thing;

    std::jthread t1([pThing](){
        doWork(pThing);
    });
    std::jthread t2([pThing](){
        doWork(pThing);
    });
    std::jthread t3([pThing](){
        doWork(pThing);
    });
    std::jthread t4([pThing](){
        doWork(pThing);
    });

    return 0;
}
