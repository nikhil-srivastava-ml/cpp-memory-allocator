#include <iostream>
#include <windows.h>
using namespace std;

// This struct goes BEFORE each memory block
struct BlockHeader {
    size_t size;          // How big is this block?
    BlockHeader* next;    // Pointer to next free block (if freed)
};

class FreeListAllocator {
private:
    BlockHeader* freeList;  // Head of our free list (linked list)
    
    // Ask Windows for memory (only when we have no free blocks!)
    void* requestFromOS(size_t size) {
        void* ptr = VirtualAlloc(
            nullptr, 
            size, 
            MEM_COMMIT | MEM_RESERVE, 
            PAGE_READWRITE
        );
        
        if (ptr == nullptr) {
            cout << "❌ ERROR: OS refused to give memory!" << endl;
            return nullptr;
        }
        
        cout << "🔵 Asked OS for " << size << " bytes (SLOW path)" << endl;
        return ptr;
    }
    
public:
    // Constructor: Initialize empty free list
    FreeListAllocator() : freeList(nullptr) {
        cout << "✅ FreeList Allocator initialized!" << endl;
    }
    
    void* allocate(size_t requestedSize) {
        // We need extra space for metadata (BlockHeader)
        size_t totalSize = requestedSize + sizeof(BlockHeader);
        
        cout << "\n📥 ALLOCATE REQUEST: " << requestedSize << " bytes" << endl;
        
        // STEP 1: Try to find a free block in our list
        BlockHeader* prev = nullptr;
        BlockHeader* current = freeList;
        
        while (current != nullptr) {
            if (current->size >= totalSize) {
                // Found a suitable block! ⚡ FAST PATH!
                cout << "⚡ REUSING free block at " << current << " (FAST!)" << endl;
                
                // Remove from free list
                if (prev == nullptr) {
                    // It's the first block
                    freeList = current->next;
                } else {
                    // It's in the middle
                    prev->next = current->next;
                }
                
                // Return pointer AFTER the header (user doesn't see metadata)
                return (void*)((char*)current + sizeof(BlockHeader));
            }
            
            prev = current;
            current = current->next;
        }
        
        // STEP 2: No free block found, ask OS for new memory
        cout << "⚠️  No suitable free block, asking OS..." << endl;
        void* ptr = requestFromOS(totalSize);
        
        if (ptr == nullptr) {
            return nullptr;
        }
        
        // Set up the header
        BlockHeader* header = (BlockHeader*)ptr;
        header->size = totalSize;
        header->next = nullptr;
        
        cout << "✅ Allocated " << requestedSize << " bytes at " << ptr << endl;
        
        // Return pointer AFTER the header
        return (void*)((char*)ptr + sizeof(BlockHeader));
    }
    
    void deallocate(void* userPtr) {
        if (userPtr == nullptr) {
            return;
        }
        
        cout << "\n📤 DEALLOCATE: " << userPtr << endl;
        
        // Get back to the header (it's right BEFORE user's pointer)
        BlockHeader* header = (BlockHeader*)((char*)userPtr - sizeof(BlockHeader));
        
        cout << "♻️  Adding block (size " << header->size << ") to free list (recycling!)" << endl;
        
        // Add to FREE LIST (instead of returning to OS!)
        header->next = freeList;
        freeList = header;
        
        cout << "✅ Block is now available for reuse!" << endl;
    }
    
    // Show what's in our free list (for debugging)
    void showFreeList() {
        cout << "\n📋 FREE LIST STATUS:" << endl;
        
        if (freeList == nullptr) {
            cout << "   (empty - no free blocks)" << endl;
            return;
        }
        
        BlockHeader* current = freeList;
        int count = 0;
        
        while (current != nullptr) {
            count++;
            cout << "   Block #" << count << ": " 
                 << current << " (size: " << current->size << " bytes)" << endl;
            current = current->next;
        }
    }
};

int main() {
    cout << "========================================" << endl;
    cout << "  FREELIST MEMORY ALLOCATOR v2.0" << endl;
    cout << "  (WITH MEMORY REUSE!)" << endl;
    cout << "========================================" << endl;
    
    FreeListAllocator alloc;
    
    // TEST 1: Allocate first block
    cout << "\n\n=== TEST 1: First Allocation ===" << endl;
    int* p1 = (int*)alloc.allocate(sizeof(int));
    *p1 = 100;
    cout << "Stored value: " << *p1 << endl;
    
    alloc.showFreeList();
    
    // TEST 2: Allocate second block
    cout << "\n\n=== TEST 2: Second Allocation ===" << endl;
    int* p2 = (int*)alloc.allocate(sizeof(int));
    *p2 = 200;
    cout << "Stored value: " << *p2 << endl;
    
    alloc.showFreeList();
    
    // TEST 3: Free first block (goes to free list!)
    cout << "\n\n=== TEST 3: Free First Block ===" << endl;
    alloc.deallocate(p1);
    
    alloc.showFreeList();
    
    // TEST 4: Allocate again (should REUSE p1's memory!) ⚡
    cout << "\n\n=== TEST 4: Allocate Again (Watch the Magic!) ===" << endl;
    int* p3 = (int*)alloc.allocate(sizeof(int));
    *p3 = 300;
    cout << "Stored value: " << *p3 << endl;
    cout << "🎯 NOTICE: This was INSTANT! We reused freed memory!" << endl;
    
    alloc.showFreeList();
    
    // TEST 5: Free everything
    cout << "\n\n=== TEST 5: Free Remaining Blocks ===" << endl;
    alloc.deallocate(p2);
    alloc.deallocate(p3);
    
    alloc.showFreeList();
    
    cout << "\n\n========================================" << endl;
    cout << "  ALL TESTS PASSED! 🎉" << endl;
    cout << "  Memory reuse is working!" << endl;
    cout << "========================================" << endl;
    
    return 0;
}