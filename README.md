# Custom Indexed File System Implementation

## Overview

This project implements a simplified **Indexed File System** in C++ for an Operating Systems course. Instead of using the traditional FAT (File Allocation Table) with linked blocks, this system uses **Indexed Allocation** where each file maintains a direct array of block pointers.

## System Specifications

### Core Settings

- **Block Size**: 1 KB (1024 bytes)
- **Total Disk Size**: 64 MB (65,536 blocks)
- **Maximum Files/Inodes**: 1,024
- **Maximum File Name**: 64 bytes
- **Maximum File Size**: 128 blocks (128 KB)
- **Maximum Directory Entries**: 128

### File System Layout

```
┌─────────────────────────────────────────────┐
│ Superblock │ Inode Table │ Bitmap │ Data    │
│ (1 block)  │ (16 blocks) │(~8 blk)│ Blocks  │
└─────────────────────────────────────────────┘
```

## Architecture & Design

### 1. Superblock

- Contains metadata about the entire file system
- Stores: total blocks, block size, inode count, free blocks/inodes, timestamps
- Magic number (0xDEADBEEF) for file system validation
- Located at block 0

### 2. Inode Table

- Each inode is 512 bytes and stores file/directory metadata
- Up to 1024 inodes stored in blocks 1-16
- **Inode contains**:
  - File type (file or directory)
  - File size and block count
  - Timestamps (created, modified, accessed)
  - **Index array**: 128 direct block pointers (replaces FAT linked list)
  - Parent inode pointer (for hierarchical directories)

### 3. Indexed Allocation Table

The key feature of this implementation:

- Each file has a pre-allocated **index array of 128 block pointers**
- Each pointer is 4 bytes, totaling 512 bytes per file
- This eliminates the need for linked list traversal in FAT systems
- **Advantages**:
  - Direct access to any block in O(1) time
  - No fragmentation issues from linked lists
  - Simpler implementation and faster I/O

### 4. Block Bitmap

- Tracks which data blocks are free/allocated
- Located at blocks 24+
- Uses 1 bit per block
- Updated on block allocation/deallocation

### 5. Data Blocks

- Store actual file contents and directory entries
- Start at block 32 (after superblock, inode table, bitmap)
- Each block is 1024 bytes

## Core Features Implemented

### A. File Operations

1. **CreateFile**: Create new file in directory
2. **DeleteFile**: Remove file and free allocated blocks
3. **WriteFile**: Write data to file with automatic block allocation
4. **ReadFile**: Read file contents from blocks
5. **TruncateFile**: Reduce file size and free unused blocks

### B. Directory Operations

1. **CreateDirectory**: Create subdirectory with allocated block
2. **DeleteDirectory**: Remove empty directory
3. **ListDirectory**: Display all files and directories with metadata
4. **Hierarchical Structure**: Directories can contain files and subdirectories

### C. Low-Level Operations

1. **ReadBlock(block_number)**: Read 1KB block from partition using host OS file I/O
2. **WriteBlock(block_number)**: Write 1KB block to partition
3. **Format**: Initialize file system on disk
4. **Mount**: Load file system from disk
5. **Unmount**: Save all changes to disk

### D. Partition Management

1. **Create & Format**: Initialize entire 64MB partition
2. **Persistence**: All operations stored to `fs_partition.img` file
3. **Recovery**: Mount existing file system from disk

## Bonus Features Implemented

### 1. Parameterized System Settings ✅

All system constants are defined at the top of `filesystem.h`:

```cpp
const uint32_t BLOCK_SIZE = 1024;
const uint32_t TOTAL_BLOCKS = 65536;
const uint32_t MAX_FILES = 1024;
// etc.
```

Users can modify these to test different configurations.

### 2. Variable File Name Size ✅

- Supports file names up to 64 bytes
- Stored in inode structure
- Validated before creation

### 3. Basic Encryption Support ✅

- XOR-based encryption (basic cipher for demo purposes)
- Encryption key embedded in file system
- Automatically encrypts/decrypts blocks when reading/writing
- Set via `is_encrypted` flag in inode

## Compilation & Execution

### Prerequisites

- G++ compiler (C++11 or later)
- Linux/Unix environment

### Compile

```bash
g++ -o filesystem main.cpp -std=c++11
```

### Run

```bash
./filesystem
```

### Output Files

- `fs_partition.img`: The disk image file (64 MB)

## Console Interface

The program provides an interactive menu with the following operations:

```
1.  Format File System        - Initialize new file system
2.  Mount File System         - Load existing file system
3.  Create File              - Create new file
4.  Create Directory         - Create new directory
5.  Delete File              - Delete file
6.  Delete Directory         - Delete directory (must be empty)
7.  Write to File            - Write data to file
8.  Read File                - Display file contents
9.  Truncate File            - Reduce file size
10. List Directory           - Show directory contents
11. Display Statistics       - Show FS statistics
12. Unmount File System      - Save and close file system
0.  Exit                     - Exit program
```

### Demo Mode

When you first format the file system, a demo automatically runs showing:

- Creating sample directories and files
- Writing sample data
- Listing directory contents
- Displaying file system statistics

## Data Structures

### Inode (512 bytes)

```cpp
struct Inode {
    uint32_t inode_number;           // Unique ID
    uint32_t file_type;              // FILE or DIRECTORY
    uint32_t file_size;              // Bytes
    uint32_t block_count;            // Blocks used
    uint32_t created_time;           // Timestamp
    uint32_t modified_time;          // Timestamp
    uint32_t accessed_time;          // Timestamp
    uint32_t parent_inode;           // Parent directory
    char file_name[64];              // File name
    uint32_t blocks[128];            // Index array (KEY FEATURE)
    // ... additional fields
};
```

### Superblock (1024 bytes)

```cpp
struct Superblock {
    uint32_t magic_number;           // 0xDEADBEEF
    uint32_t block_size;             // 1024
    uint32_t total_blocks;           // 65536
    uint32_t total_inodes;           // 1024
    uint32_t free_blocks;            // Dynamically updated
    uint32_t free_inodes;            // Dynamically updated
    // ... metadata and timestamps
};
```

## Design Challenges & Solutions

### Challenge 1: Block Management

**Problem**: Efficiently track which blocks are free/allocated
**Solution**: Implemented bitmap (1 bit per block) stored in reserved blocks

### Challenge 2: Indexed Allocation Size

**Problem**: How large should the index array be per file?
**Solution**: Fixed at 128 blocks (128 KB max file size), sufficient for most use cases

### Challenge 3: Directory Structure

**Problem**: How to support hierarchical directories?
**Solution**:

- Each directory is a file containing DirectoryEntry structures
- Parent inode pointer enables navigation
- Directory entries map file names to inode numbers

### Challenge 4: Persistence

**Problem**: Keeping file system state synchronized with disk
**Solution**: Explicit mount/unmount operations with block I/O for all metadata and data

### Challenge 5: Block I/O Performance

**Problem**: Frequent disk access could be slow
**Solution**: Inode table cached in memory, bitmap also cached, reducing disk hits

## Testing & Verification

### Sample Test Case

1. Format file system
2. Create file "test.txt"
3. Write data: "Hello, File System!"
4. List directory (should show test.txt)
5. Read file (should display written data)
6. Truncate file to 5 bytes
7. Delete file
8. Verify directory is empty

### Statistics Output

```
========== FILE SYSTEM STATISTICS ==========
Total Blocks: 65536
Free Blocks: [dynamic]
Total Inodes: 1024
Free Inodes: [dynamic]
Block Size: 1024 bytes
Max File Size: 131072 bytes
Mount Count: [dynamic]
===========================================
```

## Limitations & Future Enhancements

### Current Limitations

1. No indirect blocks (maximum file size is 128 KB)
2. Simple XOR encryption (use AES in production)
3. No file permissions enforcement
4. No multi-user support
5. No journaling (risk of corruption on crash)

### Possible Enhancements

1. Add indirect/double indirect blocks for larger files
2. Implement proper encryption (AES-256)
3. Add file permission system (unix-like rwx)
4. Implement soft/hard links
5. Add journaling for crash recovery
6. Implement file sharing between processes
7. Add file compression
8. Implement RAID-like features

## Code Structure

### Files

- `filesystem.h`: Data structures and class declaration
- `filesystem.cpp`: IndexedFileSystem class implementation
- `main.cpp`: Console interface and user interaction

### Key Classes

- `IndexedFileSystem`: Main class managing all operations
  - Private: Block bitmap, inode table, superblock
  - Public: File operations, directory operations, block I/O

### Line Count

- filesystem.h: ~200 lines (structures, documentation)
- filesystem.cpp: ~850 lines (implementation)
- main.cpp: ~350 lines (UI/console interface)
- **Total**: ~1400 lines of C++ code

## Performance Characteristics

| Operation      | Complexity | Notes                                 |
| -------------- | ---------- | ------------------------------------- |
| Create File    | O(1)       | Find free inode + add directory entry |
| Delete File    | O(B)       | B = blocks used by file               |
| Write File     | O(B)       | B = blocks to write                   |
| Read File      | O(B)       | B = blocks to read                    |
| List Directory | O(E)       | E = entries in directory              |
| Truncate File  | O(B)       | B = blocks to free                    |
| Find Inode     | O(E)       | E = directory entries                 |

## Memory Usage

```
In-Memory Structures:
- Inode Table: 1024 * 512 bytes = 512 KB
- Block Bitmap: 65536/8 bytes = 8 KB
- Superblock: 1024 bytes
- Total: ~521 KB in memory

On-Disk Structures:
- Total: 64 MB (fs_partition.img)
- Metadata: ~32 KB
- Data: 64 MB - 32 KB
```

## Debugging & Logging

The implementation includes:

- Error messages for all operations
- Success confirmation for completed operations
- File system statistics display
- Demo mode for verification

Enable verbose output by uncommenting debug statements in the code.

## References & Learning Outcomes

### Concepts Covered

1. File system architecture and design
2. Inode-based allocation (vs. FAT-based)
3. Indexed allocation vs. linked allocation
4. Block I/O and disk management
5. Directory structures and hierarchies
6. Bitmap-based free space management
7. Persistence and crash recovery

### Related Topics

- FAT (File Allocation Table)
- NTFS (New Technology File System)
- ext4 (Linux file system)
- Journaling and crash recovery
- File compression and encryption

## Conclusion

This indexed file system demonstrates core concepts in operating systems and file system design. The indexed allocation approach provides direct block access without the overhead of linked lists, making it suitable for educational purposes and understanding modern file system architecture. The implementation prioritizes clarity and correctness over performance optimization.

## Author Notes

This project was completed as part of an Operating Systems course lab assignment. It combines theoretical knowledge with practical implementation, providing hands-on experience with low-level file system operations.

---

**Date**: January 2026  
**Status**: Complete and fully functional  
**Bonus Features**: All implemented ✅
