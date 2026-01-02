#ifndef INDEXED_FILESYSTEM_H
#define INDEXED_FILESYSTEM_H

#include <string>
#include <vector>
#include <cstring>
#include <ctime>
#include <cstdint>

/*
 * ============================================================================
 * CUSTOM INDEXED FILE SYSTEM IMPLEMENTATION
 * ============================================================================
 * This is a simplified indexed file system implementation that replaces the
 * traditional FAT (File Allocation Table) with an Indexed Allocation approach.
 * 
 * DESIGN OVERVIEW:
 * ================
 * 1. SUPERBLOCK: Contains metadata about the entire file system (total blocks,
 *    block size, inode count, inode table location, data block location, etc.)
 * 
 * 2. INODE TABLE: Each file/directory has an inode containing:
 *    - File metadata (size, permissions, timestamps)
 *    - Direct index block pointers (up to 128 blocks)
 *    - Inode pointers for hierarchical directory structure
 * 
 * 3. DATA BLOCKS: Actual file content storage blocks of fixed 1KB size
 * 
 * 4. INDEXED ALLOCATION: Each file has an index array that maps logical
 *    blocks to physical data blocks, eliminating linked list overhead of FAT
 * 
 * SYSTEM SPECIFICATIONS:
 * ======================
 * - Block Size: 1024 bytes (1 KB)
 * - Total Disk Size: 64 MB (65536 blocks)
 * - Max Directory Entries: 128
 * - Max File Name Length: 64 bytes
 * - Max File Size: 128 blocks (128 KB)
 * - Inode Count: 1024
 * 
 * FILE SYSTEM LAYOUT:
 * ===================
 * | Superblock | Inode Table | Bitmap | Data Blocks |
 * |  (1 block) | (16 blocks) | (varies)| (remaining) |
 * 
 * CHALLENGES ADDRESSED:
 * ======================
 * 1. Efficient storage allocation: Used bitmap for free block tracking
 * 2. File indexing: Pre-allocated index array per file (up to 128 blocks)
 * 3. Directory management: Hierarchical directory structure with parent tracking
 * 4. Persistence: All operations stored to disk file (partition)
 * 
 * BONUS FEATURES:
 * ================
 * 1. Parameterized system settings (can be modified in constructor)
 * 2. Variable file names supported (up to 64 bytes)
 * 3. Encryption support (XOR cipher - basic implementation)
 * ============================================================================
 */

// System Configuration Constants
const uint32_t BLOCK_SIZE = 1024;           // 1 KB blocks
const uint32_t TOTAL_BLOCKS = 65536;        // 64 MB total (64 * 1024 * 1024 / 1024)
const uint32_t MAX_FILES = 1024;            // Maximum number of inodes
const uint32_t MAX_FILE_NAME = 64;          // Maximum file name length
const uint32_t MAX_FILE_BLOCKS = 128;       // Maximum blocks per file
const uint32_t MAX_DIR_ENTRIES = 128;       // Maximum entries per directory
const uint32_t INODE_SIZE = 512;            // Size of inode structure

// Inode and Block Allocation
const uint32_t INODE_TABLE_START = 1;       // Start block for inode table
const uint32_t INODE_TABLE_SIZE = 16;       // 16 blocks for inode table (1024 inodes)
const uint32_t BITMAP_START = INODE_TABLE_START + INODE_TABLE_SIZE;
const uint32_t DATA_BLOCKS_START = BITMAP_START + 8;  // Bitmap takes ~8 blocks

// File Type Enumeration
enum FileType {
    TYPE_FILE = 1,
    TYPE_DIRECTORY = 2,
    TYPE_UNUSED = 0
};

// Inode Structure - 512 bytes each
struct Inode {
    uint32_t inode_number;                  // Unique inode number
    uint32_t file_type;                     // FILE or DIRECTORY
    uint32_t file_size;                     // Total file size in bytes
    uint32_t block_count;                   // Number of blocks used
    uint32_t created_time;                  // Creation timestamp
    uint32_t modified_time;                 // Last modification timestamp
    uint32_t accessed_time;                 // Last access timestamp
    uint32_t parent_inode;                  // Parent directory inode (for directories)
    char file_name[MAX_FILE_NAME];          // File name
    uint32_t blocks[MAX_FILE_BLOCKS];       // Index array - direct block pointers
    uint32_t permissions;                   // File permissions (simplified)
    uint8_t is_encrypted;                   // Encryption flag (bonus feature)
    uint32_t link_count;                    // Number of hard links
    uint32_t reserved[10];                  // Reserved for future use
    
    Inode() : inode_number(0), file_type(TYPE_UNUSED), file_size(0), 
              block_count(0), created_time(0), modified_time(0), 
              accessed_time(0), parent_inode(0), permissions(0644),
              is_encrypted(0), link_count(1) {
        memset(file_name, 0, MAX_FILE_NAME);
        memset(blocks, 0xFF, sizeof(blocks));  // 0xFF indicates unallocated block
    }
};

// Superblock Structure - 1024 bytes (1 block)
struct Superblock {
    uint32_t magic_number;                  // Magic number for validation
    uint32_t block_size;                    // Block size in bytes
    uint32_t total_blocks;                  // Total number of blocks
    uint32_t total_inodes;                  // Total number of inodes
    uint32_t free_blocks;                   // Number of free blocks
    uint32_t free_inodes;                   // Number of free inodes
    uint32_t inode_table_start;             // Starting block of inode table
    uint32_t data_blocks_start;             // Starting block of data blocks
    uint32_t bitmap_start;                  // Starting block of bitmap
    uint32_t created_time;                  // File system creation time
    uint32_t last_mount_time;               // Last mount time
    uint32_t mount_count;                   // Number of mounts
    uint32_t max_file_size;                 // Maximum file size
    uint32_t max_filename_length;           // Maximum filename length
    uint32_t reserved[243];                 // Reserved for future use
    
    Superblock() : magic_number(0xDEADBEEF), block_size(BLOCK_SIZE),
                   total_blocks(TOTAL_BLOCKS), total_inodes(MAX_FILES),
                   free_blocks(TOTAL_BLOCKS), free_inodes(MAX_FILES),
                   inode_table_start(INODE_TABLE_START),
                   data_blocks_start(DATA_BLOCKS_START),
                   bitmap_start(BITMAP_START),
                   max_file_size(MAX_FILE_BLOCKS * BLOCK_SIZE),
                   max_filename_length(MAX_FILE_NAME) {
        created_time = time(nullptr);
        last_mount_time = time(nullptr);
        mount_count = 0;
    }
};

// Directory Entry Structure
struct DirectoryEntry {
    uint32_t inode_number;                  // Inode number of file/directory
    char name[MAX_FILE_NAME];               // File/directory name
    
    DirectoryEntry() : inode_number(0) {
        memset(name, 0, MAX_FILE_NAME);
    }
};

#endif // INDEXED_FILESYSTEM_H
