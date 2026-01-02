#include <iostream>
#include <string>
#include <cstring>
#include <sstream>
#include <cstdint>
#include "filesystem.h"
#include "filesystem.cpp"

using namespace std;

// Current working directory tracking
uint32_t current_directory_inode = 0;  // Root by default
string current_path = "/";

// Global file system instance
IndexedFileSystem* file_system = nullptr;

// ============================================================================
// UTILITY FUNCTIONS
// ============================================================================

void printWelcome() {
    cout << "\n╔══════════════════════════════════════════════════════════════╗" << endl;
    cout << "║     INDEXED FILE SYSTEM - INTERACTIVE CONSOLE INTERFACE      ║" << endl;
    cout << "║                                                              ║" << endl;
    cout << "║  A simple indexed file system implementation for OS lab      ║" << endl;
    cout << "║  Block Size: " << BLOCK_SIZE << " bytes | Total Disk: " << (TOTAL_BLOCKS * BLOCK_SIZE / (1024*1024)) << " MB                    ║" << endl;
    cout << "║  Max Files: " << MAX_FILES << " | Max File Size: " << (MAX_FILE_BLOCKS * BLOCK_SIZE / 1024) << " KB              ║" << endl;
    cout << "╚══════════════════════════════════════════════════════════════╝\n" << endl;
}

void printMenu() {
    cout << "\n========== MAIN MENU ==========" << endl;
    cout << "1.  Format File System" << endl;
    cout << "2.  Mount File System" << endl;
    cout << "3.  Create File" << endl;
    cout << "4.  Create Directory" << endl;
    cout << "5.  Delete File" << endl;
    cout << "6.  Delete Directory" << endl;
    cout << "7.  Write to File" << endl;
    cout << "8.  Read File" << endl;
    cout << "9.  Truncate File" << endl;
    cout << "10. List Directory" << endl;
    cout << "11. Display Statistics" << endl;
    cout << "12. Unmount File System" << endl;
    cout << "0.  Exit" << endl;
    cout << "==============================" << endl;
}

void printCommand(const string& cmd) {
    cout << "\n[" << current_path << "]$ " << cmd << endl;
}

// ============================================================================
// FILE OPERATIONS
// ============================================================================

void handleCreateFile() {
    string file_name;
    cout << "Enter file name: ";
    getline(cin, file_name);
    
    if (file_name.empty()) {
        cerr << "Error: File name cannot be empty" << endl;
        return;
    }
    
    if (file_system->createFile(file_name, current_directory_inode)) {
        cout << "[OK] File created successfully" << endl;
    } else {
        cerr << "[ERROR] Failed to create file" << endl;
    }
}

void handleCreateDirectory() {
    string dir_name;
    cout << "Enter directory name: ";
    getline(cin, dir_name);
    
    if (dir_name.empty()) {
        cerr << "Error: Directory name cannot be empty" << endl;
        return;
    }
    
    if (file_system->createDirectory(dir_name, current_directory_inode)) {
        cout << "[OK] Directory created successfully" << endl;
    } else {
        cerr << "[ERROR] Failed to create directory" << endl;
    }
}

void handleDeleteFile() {
    string file_name;
    cout << "Enter file name to delete: ";
    getline(cin, file_name);
    
    if (file_system->deleteFile(file_name, current_directory_inode)) {
        cout << "[OK] File deleted successfully" << endl;
    } else {
        cerr << "[ERROR] Failed to delete file" << endl;
    }
}

void handleDeleteDirectory() {
    string dir_name;
    cout << "Enter directory name to delete: ";
    getline(cin, dir_name);
    
    if (file_system->deleteDirectory(dir_name, current_directory_inode)) {
        cout << "[OK] Directory deleted successfully" << endl;
    } else {
        cerr << "[ERROR] Failed to delete directory" << endl;
    }
}

void handleWriteFile() {
    string file_name;
    cout << "Enter file name: ";
    getline(cin, file_name);
    
    cout << "Enter data (max 8KB): ";
    string data;
    getline(cin, data);
    
    if (file_system->writeFile(file_name, current_directory_inode, 
                               (const uint8_t*)data.c_str(), data.length())) {
        cout << "[OK] Data written successfully" << endl;
    } else {
        cerr << "[ERROR] Failed to write to file" << endl;
    }
}

void handleReadFile() {
    string file_name;
    cout << "Enter file name: ";
    getline(cin, file_name);
    
    uint8_t buffer[MAX_FILE_BLOCKS * BLOCK_SIZE];
    uint32_t size = 0;
    
    if (file_system->readFile(file_name, current_directory_inode, buffer, size)) {
        cout << "[OK] File contents:" << endl;
        cout << "====================" << endl;
        cout.write((const char*)buffer, size);
        cout << "\n====================" << endl;
    } else {
        cerr << "[ERROR] Failed to read file" << endl;
    }
}

void handleTruncateFile() {
    string file_name;
    cout << "Enter file name: ";
    getline(cin, file_name);
    
    uint32_t new_size;
    cout << "Enter new size (bytes): ";
    cin >> new_size;
    cin.ignore();  // Clear input buffer
    
    if (file_system->truncateFile(file_name, current_directory_inode, new_size)) {
        cout << "[OK] File truncated successfully" << endl;
    } else {
        cerr << "[ERROR] Failed to truncate file" << endl;
    }
}

void handleListDirectory() {
    file_system->listDirectory(current_directory_inode);
}

// ============================================================================
// DEMO FUNCTION - Shows file system capabilities
// ============================================================================

void runDemo() {
    cout << "\n========== RUNNING DEMO ==========" << endl;
    
    // Create sample files and directories
    cout << "\n[DEMO] Creating sample files and directories..." << endl;
    
    file_system->createDirectory("documents", current_directory_inode);
    file_system->createDirectory("media", current_directory_inode);
    
    file_system->createFile("readme.txt", current_directory_inode);
    file_system->createFile("config.ini", current_directory_inode);
    
    // Write sample data
    cout << "\n[DEMO] Writing sample data..." << endl;
    string sample_text = "This is a sample file created by the indexed file system demo.";
    file_system->writeFile("readme.txt", current_directory_inode, 
                          (const uint8_t*)sample_text.c_str(), sample_text.length());
    
    string config_text = "[Settings]\nVersion=1.0\nAuthor=OS Lab Student";
    file_system->writeFile("config.ini", current_directory_inode,
                          (const uint8_t*)config_text.c_str(), config_text.length());
    
    // Display directory listing
    cout << "\n[DEMO] Directory listing:" << endl;
    file_system->listDirectory(current_directory_inode);
    
    // Display statistics
    cout << "\n[DEMO] File system statistics:" << endl;
    file_system->displayStats();
    
    cout << "\n========== DEMO COMPLETE ==========" << endl;
}

// ============================================================================
// MAIN PROGRAM
// ============================================================================

int main() {
    printWelcome();
    
    string partition_path = "fs_partition.img";
    file_system = new IndexedFileSystem(partition_path);
    
    int choice;
    bool running = true;
    
    while (running) {
        printMenu();
        cout << "Enter choice [0-12]: ";
        cin >> choice;
        cin.ignore();  // Clear input buffer
        
        switch (choice) {
            case 1: {
                cout << "\n[OPERATION] Formatting file system..." << endl;
                if (file_system->format()) {
                    cout << "[OK] File system formatted" << endl;
                    runDemo();  // Run demo after format
                }
                break;
            }
            
            case 2: {
                cout << "\n[OPERATION] Mounting file system..." << endl;
                if (file_system->mount()) {
                    cout << "[OK] File system mounted" << endl;
                    current_directory_inode = file_system->getRootInode();
                    current_path = "/";
                }
                break;
            }
            
            case 3: {
                handleCreateFile();
                break;
            }
            
            case 4: {
                handleCreateDirectory();
                break;
            }
            
            case 5: {
                handleDeleteFile();
                break;
            }
            
            case 6: {
                handleDeleteDirectory();
                break;
            }
            
            case 7: {
                handleWriteFile();
                break;
            }
            
            case 8: {
                handleReadFile();
                break;
            }
            
            case 9: {
                handleTruncateFile();
                break;
            }
            
            case 10: {
                handleListDirectory();
                break;
            }
            
            case 11: {
                file_system->displayStats();
                break;
            }
            
            case 12: {
                cout << "\n[OPERATION] Unmounting file system..." << endl;
                file_system->unmount();
                cout << "[OK] File system unmounted" << endl;
                break;
            }
            
            case 0: {
                cout << "\n[INFO] Exiting file system..." << endl;
                cout << "[INFO] Unmounting and saving changes..." << endl;
                file_system->unmount();
                cout << "[OK] File system closed gracefully" << endl;
                running = false;
                break;
            }
            
            default: {
                cerr << "Invalid choice. Please try again." << endl;
            }
        }
    }
    
    delete file_system;
    cout << "\nThank you for using the Indexed File System!" << endl;
    
    return 0;
}
