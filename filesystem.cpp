#include "filesystem.h"
#include <fstream>
#include <iostream>
#include <cstring>
#include <ctime>
#include <algorithm>
#include <map>
#include <queue>
#include <cstdint>

using namespace std;

/*
 * ============================================================================
 * INDEXED FILE SYSTEM CLASS IMPLEMENTATION
 * ============================================================================
 * This class provides the core functionality for the indexed file system.
 * It manages inodes, data blocks, and provides both high-level file/directory
 * operations and low-level block read/write operations.
 * ============================================================================
 */

class IndexedFileSystem {
private:
    string partition_file;                  // Path to partition file
    Superblock superblock;                  // In-memory superblock
    vector<Inode> inode_table;              // In-memory inode table
    vector<uint8_t> block_bitmap;           // In-memory block bitmap
    map<uint32_t, DirectoryEntry*> directory_cache;  // Directory cache
    
    // Encryption key for bonus feature
    const uint8_t ENCRYPTION_KEY = 0xAB;
    
    /*
     * XOR-based simple encryption (Bonus Feature)
     * For production systems, use proper encryption like AES
     */
    void encryptDecryptBlock(uint8_t* data, uint32_t size) {
        for (uint32_t i = 0; i < size; i++) {
            data[i] ^= ENCRYPTION_KEY;
        }
    }
    
public:
    IndexedFileSystem(const string& partition_path) : partition_file(partition_path) {
        inode_table.resize(MAX_FILES);
        block_bitmap.resize(TOTAL_BLOCKS / 8 + 1, 0);
    }
    
    ~IndexedFileSystem() {
        // Cleanup
        for (auto& entry : directory_cache) {
            delete entry.second;
        }
    }
    
    // ========================================================================
    // LOW-LEVEL BLOCK I/O OPERATIONS
    // ========================================================================
    
    /*
     * ReadBlock: Read a single block from disk
     * Uses host OS file I/O to access partition
     */
    bool readBlock(uint32_t block_number, uint8_t* buffer) {
        if (block_number >= TOTAL_BLOCKS || !buffer) {
            cerr << "Error: Invalid block number or buffer" << endl;
            return false;
        }
        
        ifstream file(partition_file, ios::binary);
        if (!file.is_open()) {
            cerr << "Error: Cannot open partition file for reading" << endl;
            return false;
        }
        
        file.seekg(block_number * BLOCK_SIZE);
        file.read(reinterpret_cast<char*>(buffer), BLOCK_SIZE);
        file.close();
        
        return file.gcount() == BLOCK_SIZE;
    }
    
    /*
     * WriteBlock: Write a single block to disk
     * Uses host OS file I/O to persist data
     */
    bool writeBlock(uint32_t block_number, const uint8_t* buffer) {
        if (block_number >= TOTAL_BLOCKS || !buffer) {
            cerr << "Error: Invalid block number or buffer" << endl;
            return false;
        }
        
        fstream file(partition_file, ios::binary | ios::in | ios::out);
        if (!file.is_open()) {
            cerr << "Error: Cannot open partition file for writing" << endl;
            return false;
        }
        
        file.seekp(block_number * BLOCK_SIZE);
        file.write(reinterpret_cast<const char*>(buffer), BLOCK_SIZE);
        file.close();
        
        return true;
    }
    
    // ========================================================================
    // FILE SYSTEM MANAGEMENT
    // ========================================================================
    
    /*
     * Format: Create and initialize the file system
     * Creates partition file and initializes all structures
     */
    bool format() {
        cout << "Formatting file system..." << endl;
        
        // Create partition file with zero bytes
        fstream file(partition_file, ios::binary | ios::out);
        if (!file.is_open()) {
            cerr << "Error: Cannot create partition file" << endl;
            return false;
        }
        
        uint8_t zero_block[BLOCK_SIZE] = {0};
        for (uint32_t i = 0; i < TOTAL_BLOCKS; i++) {
            file.write(reinterpret_cast<char*>(zero_block), BLOCK_SIZE);
        }
        file.close();
        
        // Initialize superblock
        superblock = Superblock();
        superblock.created_time = time(nullptr);
        
        // Write superblock to block 0
        uint8_t sb_buffer[BLOCK_SIZE] = {0};
        memcpy(sb_buffer, &superblock, sizeof(Superblock));
        if (!writeBlock(0, sb_buffer)) {
            cerr << "Error: Failed to write superblock" << endl;
            return false;
        }
        
        // Initialize inode table (all inodes are free)
        for (uint32_t i = 0; i < MAX_FILES; i++) {
            inode_table[i] = Inode();
            inode_table[i].inode_number = i;
        }
        
        // Create root directory (inode 0)
        inode_table[0].inode_number = 0;
        inode_table[0].file_type = TYPE_DIRECTORY;
        inode_table[0].file_name[0] = '/';
        inode_table[0].created_time = time(nullptr);
        inode_table[0].parent_inode = 0;
        
        // Allocate first data block for root directory
        uint32_t root_block = allocateBlock();
        inode_table[0].blocks[0] = root_block;
        inode_table[0].block_count = 1;
        
        // Write inode table
        writeInodeTable();
        
        cout << "File system formatted successfully!" << endl;
        cout << "Total Blocks: " << TOTAL_BLOCKS << " (" << (TOTAL_BLOCKS * BLOCK_SIZE / (1024*1024)) << " MB)" << endl;
        cout << "Block Size: " << BLOCK_SIZE << " bytes" << endl;
        cout << "Max Files/Inodes: " << MAX_FILES << endl;
        cout << "Root directory created" << endl;
        
        return true;
    }
    
    /*
     * Mount: Load file system from disk
     */
    bool mount() {
        cout << "Mounting file system..." << endl;
        
        // Read superblock
        uint8_t sb_buffer[BLOCK_SIZE];
        if (!readBlock(0, sb_buffer)) {
            cerr << "Error: Failed to read superblock" << endl;
            return false;
        }
        
        memcpy(&superblock, sb_buffer, sizeof(Superblock));
        
        // Verify magic number
        if (superblock.magic_number != 0xDEADBEEF) {
            cerr << "Error: Invalid file system signature" << endl;
            return false;
        }
        
        // Read inode table
        readInodeTable();
        
        // Read bitmap
        readBitmap();
        
        superblock.last_mount_time = time(nullptr);
        superblock.mount_count++;
        writeBlock(0, sb_buffer);
        
        cout << "File system mounted successfully!" << endl;
        return true;
    }
    
    /*
     * Unmount: Save file system to disk
     */
    bool unmount() {
        cout << "Unmounting file system..." << endl;
        writeInodeTable();
        writeBitmap();
        
        uint8_t sb_buffer[BLOCK_SIZE] = {0};
        memcpy(sb_buffer, &superblock, sizeof(Superblock));
        writeBlock(0, sb_buffer);
        
        cout << "File system unmounted successfully!" << endl;
        return true;
    }
    
    // ========================================================================
    // BITMAP OPERATIONS
    // ========================================================================
    
    uint32_t allocateBlock() {
        for (uint32_t i = DATA_BLOCKS_START; i < TOTAL_BLOCKS; i++) {
            uint32_t byte_idx = i / 8;
            uint32_t bit_idx = i % 8;
            
            if (!(block_bitmap[byte_idx] & (1 << bit_idx))) {
                block_bitmap[byte_idx] |= (1 << bit_idx);
                superblock.free_blocks--;
                return i;
            }
        }
        return 0xFFFFFFFF;  // No free block
    }
    
    bool freeBlock(uint32_t block_number) {
        if (block_number >= TOTAL_BLOCKS || block_number < DATA_BLOCKS_START) {
            return false;
        }
        
        uint32_t byte_idx = block_number / 8;
        uint32_t bit_idx = block_number % 8;
        
        block_bitmap[byte_idx] &= ~(1 << bit_idx);
        superblock.free_blocks++;
        return true;
    }
    
    // ========================================================================
    // INODE TABLE OPERATIONS
    // ========================================================================
    
    void writeInodeTable() {
        uint8_t buffer[BLOCK_SIZE];
        uint32_t inode_idx = 0;
        
        for (uint32_t block = INODE_TABLE_START; block < INODE_TABLE_START + INODE_TABLE_SIZE; block++) {
            memset(buffer, 0, BLOCK_SIZE);
            
            uint32_t inodes_per_block = BLOCK_SIZE / INODE_SIZE;
            for (uint32_t i = 0; i < inodes_per_block && inode_idx < MAX_FILES; i++) {
                memcpy(buffer + i * INODE_SIZE, &inode_table[inode_idx], INODE_SIZE);
                inode_idx++;
            }
            
            writeBlock(block, buffer);
        }
    }
    
    void readInodeTable() {
        uint8_t buffer[BLOCK_SIZE];
        uint32_t inode_idx = 0;
        
        for (uint32_t block = INODE_TABLE_START; block < INODE_TABLE_START + INODE_TABLE_SIZE; block++) {
            readBlock(block, buffer);
            
            uint32_t inodes_per_block = BLOCK_SIZE / INODE_SIZE;
            for (uint32_t i = 0; i < inodes_per_block && inode_idx < MAX_FILES; i++) {
                memcpy(&inode_table[inode_idx], buffer + i * INODE_SIZE, INODE_SIZE);
                inode_idx++;
            }
        }
    }
    
    void writeBitmap() {
        uint32_t bitmap_blocks = (TOTAL_BLOCKS / 8 + BLOCK_SIZE - 1) / BLOCK_SIZE;
        
        for (uint32_t i = 0; i < bitmap_blocks; i++) {
            uint8_t buffer[BLOCK_SIZE] = {0};
            uint32_t copy_size = min((uint32_t)BLOCK_SIZE, (uint32_t)block_bitmap.size() - i * BLOCK_SIZE);
            memcpy(buffer, &block_bitmap[i * BLOCK_SIZE], copy_size);
            writeBlock(BITMAP_START + i, buffer);
        }
    }
    
    void readBitmap() {
        uint32_t bitmap_blocks = (TOTAL_BLOCKS / 8 + BLOCK_SIZE - 1) / BLOCK_SIZE;
        uint8_t buffer[BLOCK_SIZE];
        
        for (uint32_t i = 0; i < bitmap_blocks; i++) {
            readBlock(BITMAP_START + i, buffer);
            uint32_t copy_size = min((uint32_t)BLOCK_SIZE, (uint32_t)block_bitmap.size() - i * BLOCK_SIZE);
            memcpy(&block_bitmap[i * BLOCK_SIZE], buffer, copy_size);
        }
    }
    
    // ========================================================================
    // FILE OPERATIONS
    // ========================================================================
    
    /*
     * CreateFile: Create a new file in specified directory
     */
    bool createFile(const string& file_name, uint32_t parent_inode_num) {
        if (file_name.length() > MAX_FILE_NAME - 1) {
            cerr << "Error: File name too long" << endl;
            return false;
        }
        
        // Find free inode
        uint32_t new_inode_num = findFreeInode();
        if (new_inode_num == 0xFFFFFFFF) {
            cerr << "Error: No free inodes available" << endl;
            return false;
        }
        
        // Initialize inode
        inode_table[new_inode_num].inode_number = new_inode_num;
        inode_table[new_inode_num].file_type = TYPE_FILE;
        strcpy(inode_table[new_inode_num].file_name, file_name.c_str());
        inode_table[new_inode_num].parent_inode = parent_inode_num;
        inode_table[new_inode_num].created_time = time(nullptr);
        inode_table[new_inode_num].modified_time = time(nullptr);
        inode_table[new_inode_num].file_size = 0;
        
        // Add entry to parent directory
        addDirectoryEntry(parent_inode_num, new_inode_num, file_name);
        
        superblock.free_inodes--;
        cout << "File created: " << file_name << endl;
        return true;
    }
    
    /*
     * DeleteFile: Delete a file
     */
    bool deleteFile(const string& file_name, uint32_t parent_inode_num) {
        uint32_t file_inode_num = findInodeByName(file_name, parent_inode_num);
        if (file_inode_num == 0xFFFFFFFF) {
            cerr << "Error: File not found" << endl;
            return false;
        }
        
        Inode& file_inode = inode_table[file_inode_num];
        
        // Free all allocated blocks
        for (uint32_t i = 0; i < file_inode.block_count; i++) {
            if (file_inode.blocks[i] != 0xFFFFFFFF) {
                freeBlock(file_inode.blocks[i]);
            }
        }
        
        // Remove from directory
        removeDirectoryEntry(parent_inode_num, file_name);
        
        // Mark inode as free
        file_inode.file_type = TYPE_UNUSED;
        superblock.free_inodes++;
        
        cout << "File deleted: " << file_name << endl;
        return true;
    }
    
    /*
     * WriteFile: Write data to a file
     */
    bool writeFile(const string& file_name, uint32_t parent_inode_num, const uint8_t* data, uint32_t size) {
        uint32_t file_inode_num = findInodeByName(file_name, parent_inode_num);
        if (file_inode_num == 0xFFFFFFFF) {
            cerr << "Error: File not found" << endl;
            return false;
        }
        
        Inode& file_inode = inode_table[file_inode_num];
        uint32_t blocks_needed = (size + BLOCK_SIZE - 1) / BLOCK_SIZE;
        
        if (blocks_needed > MAX_FILE_BLOCKS) {
            cerr << "Error: File size exceeds maximum" << endl;
            return false;
        }
        
        uint32_t offset = 0;
        for (uint32_t i = 0; i < blocks_needed; i++) {
            uint32_t block_num;
            
            if (file_inode.blocks[i] == 0xFFFFFFFF) {
                block_num = allocateBlock();
                if (block_num == 0xFFFFFFFF) {
                    cerr << "Error: No free blocks available" << endl;
                    return false;
                }
                file_inode.blocks[i] = block_num;
            } else {
                block_num = file_inode.blocks[i];
            }
            
            uint32_t write_size = min((uint32_t)BLOCK_SIZE, size - offset);
            uint8_t buffer[BLOCK_SIZE] = {0};
            memcpy(buffer, data + offset, write_size);
            
            // Apply encryption if needed
            if (file_inode.is_encrypted) {
                encryptDecryptBlock(buffer, BLOCK_SIZE);
            }
            
            writeBlock(block_num, buffer);
            offset += write_size;
        }
        
        file_inode.file_size = size;
        file_inode.block_count = blocks_needed;
        file_inode.modified_time = time(nullptr);
        
        cout << "Wrote " << size << " bytes to file: " << file_name << endl;
        return true;
    }
    
    /*
     * ReadFile: Read data from a file
     */
    bool readFile(const string& file_name, uint32_t parent_inode_num, uint8_t* buffer, uint32_t& size) {
        uint32_t file_inode_num = findInodeByName(file_name, parent_inode_num);
        if (file_inode_num == 0xFFFFFFFF) {
            cerr << "Error: File not found" << endl;
            return false;
        }
        
        Inode& file_inode = inode_table[file_inode_num];
        size = file_inode.file_size;
        
        uint32_t offset = 0;
        for (uint32_t i = 0; i < file_inode.block_count && i < MAX_FILE_BLOCKS; i++) {
            if (file_inode.blocks[i] == 0xFFFFFFFF) continue;
            
            uint8_t block_buffer[BLOCK_SIZE] = {0};
            readBlock(file_inode.blocks[i], block_buffer);
            
            // Apply decryption if needed
            if (file_inode.is_encrypted) {
                encryptDecryptBlock(block_buffer, BLOCK_SIZE);
            }
            
            uint32_t read_size = min((uint32_t)BLOCK_SIZE, (uint32_t)(file_inode.file_size - offset));
            memcpy(buffer + offset, block_buffer, read_size);
            offset += read_size;
        }
        
        file_inode.accessed_time = time(nullptr);
        cout << "Read " << size << " bytes from file: " << file_name << endl;
        return true;
    }
    
    /*
     * TruncateFile: Truncate file to specified size
     */
    bool truncateFile(const string& file_name, uint32_t parent_inode_num, uint32_t new_size) {
        uint32_t file_inode_num = findInodeByName(file_name, parent_inode_num);
        if (file_inode_num == 0xFFFFFFFF) {
            cerr << "Error: File not found" << endl;
            return false;
        }
        
        Inode& file_inode = inode_table[file_inode_num];
        
        if (new_size > file_inode.file_size) {
            cerr << "Error: Cannot extend file with truncate" << endl;
            return false;
        }
        
        uint32_t new_blocks_needed = (new_size + BLOCK_SIZE - 1) / BLOCK_SIZE;
        
        // Free unused blocks
        for (uint32_t i = new_blocks_needed; i < file_inode.block_count; i++) {
            if (file_inode.blocks[i] != 0xFFFFFFFF) {
                freeBlock(file_inode.blocks[i]);
                file_inode.blocks[i] = 0xFFFFFFFF;
            }
        }
        
        file_inode.file_size = new_size;
        file_inode.block_count = new_blocks_needed;
        file_inode.modified_time = time(nullptr);
        
        cout << "File truncated to " << new_size << " bytes: " << file_name << endl;
        return true;
    }
    
    // ========================================================================
    // DIRECTORY OPERATIONS
    // ========================================================================
    
    /*
     * CreateDirectory: Create a new directory
     */
    bool createDirectory(const string& dir_name, uint32_t parent_inode_num) {
        if (dir_name.length() > MAX_FILE_NAME - 1) {
            cerr << "Error: Directory name too long" << endl;
            return false;
        }
        
        // Find free inode
        uint32_t new_inode_num = findFreeInode();
        if (new_inode_num == 0xFFFFFFFF) {
            cerr << "Error: No free inodes available" << endl;
            return false;
        }
        
        // Allocate first data block for directory
        uint32_t dir_block = allocateBlock();
        if (dir_block == 0xFFFFFFFF) {
            cerr << "Error: No free blocks available" << endl;
            return false;
        }
        
        // Initialize inode
        inode_table[new_inode_num].inode_number = new_inode_num;
        inode_table[new_inode_num].file_type = TYPE_DIRECTORY;
        strcpy(inode_table[new_inode_num].file_name, dir_name.c_str());
        inode_table[new_inode_num].parent_inode = parent_inode_num;
        inode_table[new_inode_num].created_time = time(nullptr);
        inode_table[new_inode_num].blocks[0] = dir_block;
        inode_table[new_inode_num].block_count = 1;
        
        // Add entry to parent directory
        addDirectoryEntry(parent_inode_num, new_inode_num, dir_name);
        
        superblock.free_inodes--;
        cout << "Directory created: " << dir_name << endl;
        return true;
    }
    
    /*
     * DeleteDirectory: Delete a directory (must be empty)
     */
    bool deleteDirectory(const string& dir_name, uint32_t parent_inode_num) {
        uint32_t dir_inode_num = findInodeByName(dir_name, parent_inode_num);
        if (dir_inode_num == 0xFFFFFFFF) {
            cerr << "Error: Directory not found" << endl;
            return false;
        }
        
        Inode& dir_inode = inode_table[dir_inode_num];
        
        if (dir_inode.file_type != TYPE_DIRECTORY) {
            cerr << "Error: Not a directory" << endl;
            return false;
        }
        
        // Check if directory is empty
        if (!isDirectoryEmpty(dir_inode_num)) {
            cerr << "Error: Directory is not empty" << endl;
            return false;
        }
        
        // Free directory block
        for (uint32_t i = 0; i < dir_inode.block_count; i++) {
            if (dir_inode.blocks[i] != 0xFFFFFFFF) {
                freeBlock(dir_inode.blocks[i]);
            }
        }
        
        // Remove from parent directory
        removeDirectoryEntry(parent_inode_num, dir_name);
        
        // Mark inode as free
        dir_inode.file_type = TYPE_UNUSED;
        superblock.free_inodes++;
        
        cout << "Directory deleted: " << dir_name << endl;
        return true;
    }
    
    /*
     * ListDirectory: List all files and directories in a directory
     */
    void listDirectory(uint32_t inode_num) {
        if (inode_num >= MAX_FILES || inode_table[inode_num].file_type != TYPE_DIRECTORY) {
            cerr << "Error: Invalid directory inode" << endl;
            return;
        }
        
        cout << "\nDirectory contents:" << endl;
        cout << "====================" << endl;
        
        Inode& dir_inode = inode_table[inode_num];
        
        for (uint32_t block_idx = 0; block_idx < dir_inode.block_count; block_idx++) {
            if (dir_inode.blocks[block_idx] == 0xFFFFFFFF) continue;
            
            uint8_t buffer[BLOCK_SIZE];
            readBlock(dir_inode.blocks[block_idx], buffer);
            
            uint32_t entries_per_block = BLOCK_SIZE / sizeof(DirectoryEntry);
            DirectoryEntry* entries = (DirectoryEntry*)buffer;
            
            for (uint32_t i = 0; i < entries_per_block; i++) {
                if (entries[i].inode_number != 0 && entries[i].inode_number < MAX_FILES) {
                    uint32_t child_inode_num = entries[i].inode_number;
                    Inode& child = inode_table[child_inode_num];
                    
                    if (child.file_type != TYPE_UNUSED) {
                        string type = (child.file_type == TYPE_DIRECTORY) ? "[DIR]  " : "[FILE] ";
                        cout << type << entries[i].name << "\t Size: " << child.file_size 
                             << " bytes\tBlocks: " << child.block_count << endl;
                    }
                }
            }
        }
        cout << endl;
    }
    
    // ========================================================================
    // HELPER FUNCTIONS
    // ========================================================================
    
    uint32_t findFreeInode() {
        for (uint32_t i = 1; i < MAX_FILES; i++) {  // Skip inode 0 (root)
            if (inode_table[i].file_type == TYPE_UNUSED) {
                return i;
            }
        }
        return 0xFFFFFFFF;
    }
    
    uint32_t findInodeByName(const string& name, uint32_t parent_inode_num) {
        if (parent_inode_num >= MAX_FILES || inode_table[parent_inode_num].file_type != TYPE_DIRECTORY) {
            return 0xFFFFFFFF;
        }
        
        Inode& parent = inode_table[parent_inode_num];
        
        for (uint32_t block_idx = 0; block_idx < parent.block_count; block_idx++) {
            if (parent.blocks[block_idx] == 0xFFFFFFFF) continue;
            
            uint8_t buffer[BLOCK_SIZE];
            readBlock(parent.blocks[block_idx], buffer);
            
            uint32_t entries_per_block = BLOCK_SIZE / sizeof(DirectoryEntry);
            DirectoryEntry* entries = (DirectoryEntry*)buffer;
            
            for (uint32_t i = 0; i < entries_per_block; i++) {
                if (entries[i].inode_number != 0 && string(entries[i].name) == name) {
                    return entries[i].inode_number;
                }
            }
        }
        return 0xFFFFFFFF;
    }
    
    void addDirectoryEntry(uint32_t parent_inode_num, uint32_t child_inode_num, const string& name) {
        Inode& parent = inode_table[parent_inode_num];
        
        for (uint32_t block_idx = 0; block_idx < parent.block_count; block_idx++) {
            if (parent.blocks[block_idx] == 0xFFFFFFFF) continue;
            
            uint8_t buffer[BLOCK_SIZE];
            readBlock(parent.blocks[block_idx], buffer);
            
            uint32_t entries_per_block = BLOCK_SIZE / sizeof(DirectoryEntry);
            DirectoryEntry* entries = (DirectoryEntry*)buffer;
            
            for (uint32_t i = 0; i < entries_per_block; i++) {
                if (entries[i].inode_number == 0) {
                    entries[i].inode_number = child_inode_num;
                    strcpy(entries[i].name, name.c_str());
                    writeBlock(parent.blocks[block_idx], buffer);
                    return;
                }
            }
        }
    }
    
    void removeDirectoryEntry(uint32_t parent_inode_num, const string& name) {
        Inode& parent = inode_table[parent_inode_num];
        
        for (uint32_t block_idx = 0; block_idx < parent.block_count; block_idx++) {
            if (parent.blocks[block_idx] == 0xFFFFFFFF) continue;
            
            uint8_t buffer[BLOCK_SIZE];
            readBlock(parent.blocks[block_idx], buffer);
            
            uint32_t entries_per_block = BLOCK_SIZE / sizeof(DirectoryEntry);
            DirectoryEntry* entries = (DirectoryEntry*)buffer;
            
            for (uint32_t i = 0; i < entries_per_block; i++) {
                if (string(entries[i].name) == name) {
                    entries[i].inode_number = 0;
                    memset(entries[i].name, 0, MAX_FILE_NAME);
                    writeBlock(parent.blocks[block_idx], buffer);
                    return;
                }
            }
        }
    }
    
    bool isDirectoryEmpty(uint32_t inode_num) {
        Inode& dir = inode_table[inode_num];
        
        for (uint32_t block_idx = 0; block_idx < dir.block_count; block_idx++) {
            if (dir.blocks[block_idx] == 0xFFFFFFFF) continue;
            
            uint8_t buffer[BLOCK_SIZE];
            readBlock(dir.blocks[block_idx], buffer);
            
            uint32_t entries_per_block = BLOCK_SIZE / sizeof(DirectoryEntry);
            DirectoryEntry* entries = (DirectoryEntry*)buffer;
            
            for (uint32_t i = 0; i < entries_per_block; i++) {
                if (entries[i].inode_number != 0) {
                    return false;
                }
            }
        }
        return true;
    }
    
    uint32_t getRootInode() {
        return 0;  // Root is always inode 0
    }
    
    void displayStats() {
        cout << "\n========== FILE SYSTEM STATISTICS ==========" << endl;
        cout << "Total Blocks: " << superblock.total_blocks << endl;
        cout << "Free Blocks: " << superblock.free_blocks << endl;
        cout << "Total Inodes: " << superblock.total_inodes << endl;
        cout << "Free Inodes: " << superblock.free_inodes << endl;
        cout << "Block Size: " << superblock.block_size << " bytes" << endl;
        cout << "Max File Size: " << superblock.max_file_size << " bytes" << endl;
        cout << "Mount Count: " << superblock.mount_count << endl;
        cout << "==========================================" << endl;
    }
};
