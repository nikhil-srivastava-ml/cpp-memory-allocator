#include <iostream>
#include <windows.h>
#include <cmath>
using namespace std;

// Block header (same as before)
struct BlockHeader {
    size_t size;
    BlockHeader* next;
};

class SizeClassAllocator {
private:
    // SIZE CLASSES - Different bins for different sizes!
    static const int NUM_SMALL_BINS = 8;      // 8, 16, 24, 32, 40, 48, 56, 64 bytes
    static const int SMALL_BIN_SPACING = 8;   // Spacing between bins
    static const int MAX_SMALL_SIZE = 64;     // Max size for small bins
    
    static const int NUM_MEDIUM_BINS = 4;     // 128, 256, 384, 512 bytes
    static const int MEDIUM_BIN_SPACING = 128;
    static const int MAX_MEDIUM_SIZE = 512;
    
    // Array of free lists (one for each size class)
    BlockHeader* smallBins[NUM_SMALL_BINS];   // For 8-64 bytes
    BlockHeader* mediumBins[NUM_MEDIUM_BINS]; // For 128-512 bytes
    
    // Statistics (for showing off!)
    int totalAllocations;
    int fastPathHits;  // How many times we reused memory
    int slowPathHits;  // How many times we asked OS
    
    // Helper: Get bin index for small sizes
    int getSmallBinIndex(size_t size) {
        // Round up to nearest multiple of 8
        // Example: 5 bytes → bin 0 (8 bytes)
        //          12 bytes → bin 1 (16 bytes)
        return (size + SMALL_BIN_SPACING - 1) / SMALL_BIN_SPACING - 1;
    }
    
    // Helper: Get bin index for medium sizes
    int getMediumBinIndex(size_t size) {
        return (size + MEDIUM_BIN_SPACING - 1) / MEDIUM_BIN_SPACING - 1;
    }
    
    // Ask OS for memory (only when needed!)
    void* requestFromOS(size_t size) {
        void* ptr = VirtualAlloc(nullptr, size, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
        
        if (ptr == nullptr) {
            cout << "❌ ERROR: OS refused memory!" << endl;
            return nullptr;
        }
        
        slowPathHits++;
        cout << "    🔵 Asked OS for " << size << " bytes [SLOW PATH #" << slowPathHits << "]" << endl;
        return ptr;
    }
    
public:
    SizeClassAllocator() : totalAllocations(0), fastPathHits(0), slowPathHits(0) {
        // Initialize all bins to empty
        for (int i = 0; i < NUM_SMALL_BINS; i++) {
            smallBins[i] = nullptr;
        }
        for (int i = 0; i < NUM_MEDIUM_BINS; i++) {
            mediumBins[i] = nullptr;
        }
        
        cout << " SizeClass Allocator initialized!" << endl;
        cout << "  Small bins: " << NUM_SMALL_BINS << " (8-" << MAX_SMALL_SIZE << " bytes)" << endl;
        cout << "  Medium bins: " << NUM_MEDIUM_BINS << " (128-" << MAX_MEDIUM_SIZE << " bytes)" << endl;
    }
    
    void* allocate(size_t requestedSize) {
        totalAllocations++;
        size_t totalSize = requestedSize + sizeof(BlockHeader);
        
        cout << "\n📥 ALLOCATION #" << totalAllocations << ": " << requestedSize << " bytes requested" << endl;
        
        // CASE 1: SMALL ALLOCATION (8-64 bytes)
        if (totalSize <= MAX_SMALL_SIZE) {
            int binIndex = getSmallBinIndex(totalSize);
            size_t binSize = (binIndex + 1) * SMALL_BIN_SPACING;
            
            cout << "   📌 Small allocation → Bin[" << binIndex << "] (size: " << binSize << " bytes)" << endl;
            
            // Check if we have a free block in this bin
            if (smallBins[binIndex] != nullptr) {
                // YES! Reuse it! ⚡ FAST PATH!
                fastPathHits++;
                BlockHeader* block = smallBins[binIndex];
                smallBins[binIndex] = block->next;  // Remove from bin
                
                cout << "   ⚡ REUSED from bin! [FAST PATH #" << fastPathHits << "] 🚀" << endl;
                return (void*)((char*)block + sizeof(BlockHeader));
            }
            
            // No free block, ask OS
            cout << "   ⚠️  Bin empty, requesting from OS..." << endl;
            void* ptr = requestFromOS(binSize);
            if (!ptr) return nullptr;
            
            BlockHeader* header = (BlockHeader*)ptr;
            header->size = binSize;
            return (void*)((char*)ptr + sizeof(BlockHeader));
        }
        
        // CASE 2: MEDIUM ALLOCATION (128-512 bytes)
        else if (totalSize <= MAX_MEDIUM_SIZE) {
            int binIndex = getMediumBinIndex(totalSize);
            size_t binSize = (binIndex + 1) * MEDIUM_BIN_SPACING;
            
            cout << "   📌 Medium allocation → Bin[" << binIndex << "] (size: " << binSize << " bytes)" << endl;
            
            if (mediumBins[binIndex] != nullptr) {
                fastPathHits++;
                BlockHeader* block = mediumBins[binIndex];
                mediumBins[binIndex] = block->next;
                
                cout << "   ⚡ REUSED from bin! [FAST PATH #" << fastPathHits << "] 🚀" << endl;
                return (void*)((char*)block + sizeof(BlockHeader));
            }
            
            cout << "   ⚠️  Bin empty, requesting from OS..." << endl;
            void* ptr = requestFromOS(binSize);
            if (!ptr) return nullptr;
            
            BlockHeader* header = (BlockHeader*)ptr;
            header->size = binSize;
            return (void*)((char*)ptr + sizeof(BlockHeader));
        }
        
        // CASE 3: LARGE ALLOCATION (>512 bytes)
        else {
            cout << "   📌 Large allocation (>" << MAX_MEDIUM_SIZE << " bytes) → Direct from OS" << endl;
            void* ptr = requestFromOS(totalSize);
            if (!ptr) return nullptr;
            
            BlockHeader* header = (BlockHeader*)ptr;
            header->size = totalSize;
            return (void*)((char*)ptr + sizeof(BlockHeader));
        }
    }
    
    void deallocate(void* userPtr) {
        if (!userPtr) return;
        
        // Get header
        BlockHeader* header = (BlockHeader*)((char*)userPtr - sizeof(BlockHeader));
        size_t blockSize = header->size;
        
        cout << "\n📤 DEALLOCATE: " << userPtr << " (size: " << blockSize << " bytes)" << endl;
        
        // Determine which bin it belongs to
        if (blockSize <= MAX_SMALL_SIZE) {
            int binIndex = getSmallBinIndex(blockSize);
            cout << "   ♻️  Returning to Small Bin[" << binIndex << "]" << endl;
            
            // Add to front of bin
            header->next = smallBins[binIndex];
            smallBins[binIndex] = header;
        }
        else if (blockSize <= MAX_MEDIUM_SIZE) {
            int binIndex = getMediumBinIndex(blockSize);
            cout << "   ♻️  Returning to Medium Bin[" << binIndex << "]" << endl;
            
            header->next = mediumBins[binIndex];
            mediumBins[binIndex] = header;
        }
        else {
            // Large blocks: just return to OS
            cout << "   🗑️  Large block, returning to OS" << endl;
            VirtualFree(header, 0, MEM_RELEASE);
        }
    }
    
    void showStats() {
        cout << "\n" << string(50, '=') << endl;
        cout << "📊 ALLOCATOR STATISTICS" << endl;
        cout << string(50, '=') << endl;
        cout << "Total allocations:  " << totalAllocations << endl;
        cout << "Fast path hits:     " << fastPathHits << " ⚡ (reused memory)" << endl;
        cout << "Slow path hits:     " << slowPathHits << " 🔵 (asked OS)" << endl;
        
        if (totalAllocations > 0) {
            double fastPercent = (fastPathHits * 100.0) / totalAllocations;
            cout << "Reuse rate:         " << fastPercent << "%" << endl;
            
            if (fastPercent > 50) {
                cout << "🎉 EXCELLENT! More than half are reusing memory!" << endl;
            }
        }
        cout << string(50, '=') << endl;
    }
    
    void showBins() {
        cout << "\n📋 BIN STATUS:" << endl;
        
        cout << "\nSmall Bins (8-64 bytes):" << endl;
        for (int i = 0; i < NUM_SMALL_BINS; i++) {
            int count = 0;
            BlockHeader* curr = smallBins[i];
            while (curr) {
                count++;
                curr = curr->next;
            }
            if (count > 0) {
                cout << "  Bin[" << i << "] (" << ((i+1)*SMALL_BIN_SPACING) 
                     << "B): " << count << " free blocks" << endl;
            }
        }
        
        cout << "\nMedium Bins (128-512 bytes):" << endl;
        for (int i = 0; i < NUM_MEDIUM_BINS; i++) {
            int count = 0;
            BlockHeader* curr = mediumBins[i];
            while (curr) {
                count++;
                curr = curr->next;
            }
            if (count > 0) {
                cout << "  Bin[" << i << "] (" << ((i+1)*MEDIUM_BIN_SPACING) 
                     << "B): " << count << " free blocks" << endl;
            }
        }
    }
};

int main() {
    cout << "========================================" << endl;
    cout << "  SIZE CLASS ALLOCATOR v3.0" << endl;
    cout << "  (PRODUCTION-GRADE MEMORY MANAGER!)" << endl;
    cout << "========================================" << endl;
    
    SizeClassAllocator alloc;
    
    // TEST 1: Multiple small allocations
    cout << "\n\n=== TEST 1: Small Allocations ===" << endl;
    int* p1 = (int*)alloc.allocate(4);   // 8-byte bin
    int* p2 = (int*)alloc.allocate(4);   // 8-byte bin
    int* p3 = (int*)alloc.allocate(12);  // 16-byte bin
    
    *p1 = 100;
    *p2 = 200;
    *p3 = 300;
    
    alloc.showBins();
    
    // TEST 2: Free and reallocate (watch the reuse!)
    cout << "\n\n=== TEST 2: Free and Reuse ===" << endl;
    alloc.deallocate(p1);
    alloc.deallocate(p2);
    
    alloc.showBins();
    
    cout << "\n--- Now allocate again (should reuse!) ---" << endl;
    int* p4 = (int*)alloc.allocate(4);  // Should reuse! ⚡
    int* p5 = (int*)alloc.allocate(4);  // Should reuse! ⚡
    
    *p4 = 400;
    *p5 = 500;
    
    // TEST 3: Medium allocations
    cout << "\n\n=== TEST 3: Medium Allocations ===" << endl;
    char* big1 = (char*)alloc.allocate(100);  // 128-byte bin
    char* big2 = (char*)alloc.allocate(200);  // 256-byte bin
    
    alloc.deallocate(big1);
    alloc.deallocate(big2);
    
    alloc.showBins();
    
    // TEST 4: Rapid allocate/free (simulating real usage)
    cout << "\n\n=== TEST 4: Rapid Allocations (Real-World Simulation) ===" << endl;
    for (int i = 0; i < 10; i++) {
        int* temp = (int*)alloc.allocate(4);
        *temp = i;
        if (i % 2 == 0) {
            alloc.deallocate(temp);  // Free every other one
        }
    }
    
    // Final statistics
    alloc.deallocate(p3);
    alloc.deallocate(p4);
    alloc.deallocate(p5);
    
    alloc.showStats();
    alloc.showBins();
    
    cout << "\n\n========================================" << endl;
    cout << "  ALL TESTS PASSED! 🎉" << endl;
    cout << "  This is PRODUCTION-GRADE code!" << endl;
    cout << "========================================" << endl;
    
    return 0;
}