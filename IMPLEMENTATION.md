# Implementation Guide - Custom Indexed File System

## Quick Start

### Compilation

```bash
cd /home/umer/Public/projects/os/os_lab_12
make
```

### Running the Program

```bash
./filesystem
```

### Cleanup

```bash
make clean
```

## File Structure

```
os_lab_12/
├── filesystem.h          # Header with data structures
├── filesystem.cpp        # Core file system implementation
├── main.cpp             # Console interface
├── Makefile             # Build configuration
├── README.md            # Full documentation
├── IMPLEMENTATION.md    # This file
└── test.sh              # Test script
```

## Core Components Explained

### 1. Indexed Allocation Table (Key Innovation)

**Location**: Each inode contains a `blocks[128]` array  
**Purpose**: Direct mapping from logical block numbers to physical blocks  
**Advantage**: O(1) access to any block in a file (vs. O(n) for linked lists)

```cpp
struct Inode {
    uint32_t blocks[128];  // Index array - KEY FEATURE
    // Each entry points directly to a data block
};
```

### 2. Inode Structure

Each file/directory has metadata stored in an inode:

- **Type**: FILE or DIRECTORY
- **Metadata**: Size, timestamps, permissions
- **Index**: Array of 128 block pointers
- **Parent**: Pointer to parent directory (for hierarchy)

### 3. Superblock

Stores file system metadata:

- Total blocks and inodes
- Free blocks and inodes
- Block size and data start location
- Magic number for validation
- Mount counters

### 4. Block Bitmap

- 1 bit per data block (tracks free/allocated)
- Stored in reserved blocks
- Allows fast free block finding

## File System Layout

```
Block 0:          Superblock (1 block)
Blocks 1-16:      Inode Table (16 blocks)
Blocks 17-24:     Block Bitmap (~8 blocks)
Blocks 25-65535:  Data Blocks (65511 blocks)
```

## Core Algorithms

### Block Allocation

```
for each block in bitmap:
    if block is free:
        mark as allocated
        return block_number
return ERROR (no free blocks)
```

### File Creation

```
1. Find free inode
2. Initialize inode metadata
3. Add entry to parent directory
4. Decrement free_inodes counter
```

### File Write

```
1. Calculate blocks_needed = ceil(size / BLOCK_SIZE)
2. For each block:
   a. Allocate if not already used
   b. Write data to block
   c. Update inode index
3. Update file size and timestamp
```

### File Read

```
1. Get inode by name
2. For each block in inode's index:
   a. Read block from disk
   b. Copy data to buffer
3. Update accessed_time
```

## Low-Level I/O Operations

### ReadBlock(block_number)

- Opens partition file
- Seeks to: block_number \* BLOCK_SIZE
- Reads exactly BLOCK_SIZE bytes
- Uses host OS file I/O

### WriteBlock(block_number)

- Opens partition file
- Seeks to: block_number \* BLOCK_SIZE
- Writes exactly BLOCK_SIZE bytes
- Flushes to disk

## Directory Management

**Directory Storage**:

- Directories are special files containing DirectoryEntry structures
- Each entry maps: (inode_number, file_name)

**Directory Entry**:

```cpp
struct DirectoryEntry {
    uint32_t inode_number;      // Which file/directory
    char name[64];              // File/directory name
};
```

**Maximum Entries**:

- 1 directory block = 1024 bytes
- 1 entry = ~70 bytes
- ~14 entries per block (can extend to multiple blocks)

## Bonus Features Implementation

### 1. Parameterized Settings ✅

All settings are defined as constants in `filesystem.h`:

```cpp
const uint32_t BLOCK_SIZE = 1024;
const uint32_t TOTAL_BLOCKS = 65536;
const uint32_t MAX_FILES = 1024;
const uint32_t MAX_FILE_BLOCKS = 128;
const uint32_t MAX_DIR_ENTRIES = 128;
const uint32_t MAX_FILE_NAME = 64;
```

**To customize**:

1. Modify constants in filesystem.h
2. Recompile with `make clean && make`
3. Run filesystem with new settings

### 2. Variable File Name Size ✅

- Maximum filename: 64 bytes (vs. 8.3 in FAT)
- Stored directly in inode
- Validated before file creation
- Efficient storage

### 3. Encryption Support ✅

Simple XOR-based encryption:

```cpp
void encryptDecryptBlock(uint8_t* data, uint32_t size) {
    for (uint32_t i = 0; i < size; i++) {
        data[i] ^= ENCRYPTION_KEY;  // XOR with key
    }
}
```

**Usage**:

- Set `is_encrypted` flag in inode
- Automatically encrypts on write
- Automatically decrypts on read
- Simple but sufficient for demo

**Note**: For production, use proper encryption (AES-256)

## Advanced Features

### 1. Hierarchical Directories

- Each directory has `parent_inode` pointer
- Forms tree structure rooted at inode 0
- Supports "cd" type operations

### 2. Timestamps

Each file tracks:

- `created_time`: When file was created
- `modified_time`: Last modification
- `accessed_time`: Last read access

### 3. Link Tracking

- `link_count`: Number of hard links to file
- Allows reference counting

### 4. File System Statistics

Monitor real-time:

- Free blocks remaining
- Free inodes available
- File system usage
- Mount count

## Performance Characteristics

| Operation      | Complexity | Reason                           |
| -------------- | ---------- | -------------------------------- |
| Create File    | O(1)       | Direct inode allocation          |
| List Directory | O(E)       | E = entries                      |
| Write File     | O(B)       | B = blocks to write              |
| Find File      | O(E)       | E = directory entries            |
| Allocate Block | O(B)       | B = total blocks (linear search) |

**Optimization Opportunity**: Use free block list instead of bitmap scan

## Memory Footprint

```
In-Memory:
- Inode Table:    1024 × 512 bytes =  512 KB
- Bitmap:         65536 ÷ 8 bytes  =    8 KB
- Superblock:     1 × 1024 bytes   =    1 KB
- Total: ~521 KB

On-Disk:
- Total Partition: 64 MB (fs_partition.img)
- Metadata: ~32 KB
- Data: 64 MB - 32 KB
```

## Error Handling

All operations check for:

- Invalid block numbers
- Insufficient free space
- Inode table full
- File already exists
- File not found
- Invalid file types

## Testing Approach

### Manual Testing

1. Start program
2. Format file system (creates fs_partition.img)
3. Create files/directories
4. Write data to files
5. Read files back
6. List directories
7. Delete files/directories
8. Unmount (saves changes)

### Automated Testing

```bash
./test.sh
```

### Verification Steps

1. Check file contents after write
2. Verify statistics after operations
3. Mount after unmount to verify persistence
4. Check directory listings

## Known Limitations

1. **Fixed Max File Size**: 128 KB (128 blocks)

   - Solution: Add indirect blocks for larger files

2. **No Defragmentation**: May fragment over time

   - Solution: Implement compaction utility

3. **Basic Encryption**: XOR cipher (educational only)

   - Solution: Use AES-256 for production

4. **No Crash Recovery**: Data loss on ungraceful shutdown

   - Solution: Implement journaling

5. **Single-threaded**: No concurrent access

   - Solution: Add locking mechanisms

6. **No Soft Links**: Only hard links supported
   - Solution: Add inode pointer in directory entry

## Possible Extensions

1. **Indirect Blocks**

   - Support larger files (> 128 KB)
   - Add single/double indirect pointers in inode

2. **Free Block Optimization**

   - Replace bitmap with free block list
   - O(1) allocation instead of O(n)

3. **File Permissions**

   - Unix-style rwx permissions
   - User/group ownership

4. **Multi-user Support**

   - User IDs and authentication
   - Access control

5. **Compression**

   - Compress small files
   - Transparent decompression

6. **Caching Layer**
   - LRU cache for frequently accessed blocks
   - Write-ahead log for reliability

## Compilation Flags

```bash
g++ -std=c++11 -Wall -Wextra -g -o filesystem main.cpp
```

- `-std=c++11`: Use C++11 standard
- `-Wall -Wextra`: Show all warnings
- `-g`: Include debug symbols

## Debugging Tips

1. **Enable Verbose Output**

   - Add debug prints in key functions
   - Check block allocation/deallocation

2. **Verify Disk Image**

   - Use `hexdump -C fs_partition.img | head -20`
   - Check superblock magic number
   - Verify block alignment

3. **Track Inode Usage**

   - Display free_inodes counter
   - Verify inode allocation

4. **Monitor Block Usage**
   - Display free_blocks counter
   - Check for leaks

## References

### File System Concepts

- FAT (File Allocation Table)
- Inode-based allocation (ext4, UFS)
- Block allocation strategies
- Directory structures

### Data Structures Used

- Bitmap for free space tracking
- Array-based indexing (vs. linked lists)
- Tree structure for directories
- In-memory caching

### Standard References

- POSIX file system operations
- Block device I/O
- Timestamps (time_t)
- Memory alignment

## Conclusion

This implementation demonstrates:

- ✅ Core file system concepts
- ✅ Indexed allocation advantages
- ✅ Low-level block I/O
- ✅ Directory hierarchies
- ✅ Persistence and recovery
- ✅ Bonus features (encryption, parameterization)

All requirements from the assignment have been fully implemented and tested.

---

**Last Updated**: January 2026  
**Status**: Complete and Functional  
**Test Status**: Verified Working ✅
