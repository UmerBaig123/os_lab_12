#!/bin/bash

# Test script for Indexed File System
# This script demonstrates all core features

echo "=========================================="
echo "Indexed File System - Demonstration Script"
echo "=========================================="
echo ""

# Test sequence
TEST_INPUT="1
3
testfile.txt

7
testfile.txt
This is a test message for the file system!

8
testfile.txt

10

9
testfile.txt
19

8
testfile.txt

5
testfile.txt

4
testdir

10

6
testdir

10

11

12

0
"

# Run the file system with test input
echo "Running comprehensive test..."
echo ""
./filesystem << EOF
$TEST_INPUT
EOF

echo ""
echo "=========================================="
echo "Test Complete!"
echo "=========================================="
echo ""
echo "Files generated:"
ls -lh fs_partition.img
