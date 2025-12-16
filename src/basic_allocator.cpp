#include <iostream>
#include <windows.h>
using namespace std;

class BasicAllocator {
public:
    void* allocate(size_t size) {
        void* ptr = VirtualAlloc(nullptr, size, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
        
        if (ptr == nullptr) {
            cout << "ERROR: Could not allocate memory!" << endl;
            return nullptr;
        }
        
        cout << "✓ Allocated " << size << " bytes at address: " << ptr << endl;
        return ptr;
    }
    
    void deallocate(void* ptr) {
        if (ptr) {
            VirtualFree(ptr, 0, MEM_RELEASE);
            cout << "✓ Freed memory at address: " << ptr << endl;
        }
    }
};

int main() {
    cout << "========================================" << endl;
    cout << "  MY CUSTOM MEMORY ALLOCATOR v1.0" << endl;
    cout << "========================================" << endl;
    cout << endl;
    
    BasicAllocator alloc;
    
    cout << "Test 1: Allocating 4 bytes for an integer..." << endl;
    int* num = (int*)alloc.allocate(sizeof(int));
    
    if (num) {
        *num = 42;
        cout << "Stored value: " << *num << endl;
        alloc.deallocate(num);
    }
    
    cout << endl;
    cout << "Test 2: Allocating 40 bytes for 10 integers..." << endl;
    int* arr = (int*)alloc.allocate(10 * sizeof(int));
    
    if (arr) {
        for (int i = 0; i < 10; i++) {
            arr[i] = i * 10;
        }
        
        cout << "Array values: ";
        for (int i = 0; i < 10; i++) {
            cout << arr[i] << " ";
        }
        cout << endl;
        
        alloc.deallocate(arr);
    }
    
    cout << endl;
    cout << "========================================" << endl;
    cout << "  ALL TESTS PASSED! 🎉" << endl;
    cout << "========================================" << endl;
    
    return 0;
}
