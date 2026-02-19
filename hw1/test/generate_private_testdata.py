#!/usr/bin/env python3
"""
Generate test data for private checker
"""

import os
import struct
import shutil

def create_index_file(paragraph_lengths, filename):
    """Create binary index file with paragraph lengths"""
    with open(filename, 'wb') as f:
        for length in paragraph_lengths:
            f.write(struct.pack('B', length))

def create_note_file(paragraphs, filename):
    """Create note.txt file with paragraphs"""
    with open(filename, 'w') as f:
        f.write(''.join(paragraphs))

def generate_test_data():
    """Generate all private test data"""
    
    # Create test directory
    test_dir = "private_testcases"
    if os.path.exists(test_dir):
        shutil.rmtree(test_dir)
    os.makedirs(test_dir)
    
    # ================= P1: Multiple Clients Read =================
    p1_dir = os.path.join(test_dir, "P1")
    os.makedirs(p1_dir)
    
    # Initial files
    create_index_file([5, 5, 5, 5], os.path.join(p1_dir, "index"))
    create_note_file(["aaaaa", "bbbbb", "ccccc", "ddddd"], os.path.join(p1_dir, "note.txt"))
    
    # Client 1 commands
    with open(os.path.join(p1_dir, "testcase-p1-1.in"), 'w') as f:
        f.write("read 0\n")
        f.write("read 2\n")
        f.write("exit\n")
    
    # Client 2 commands  
    with open(os.path.join(p1_dir, "testcase-p1-2.in"), 'w') as f:
        f.write("read 1\n")
        f.write("read 3\n")
        f.write("exit\n")
    
    # Expected output
    with open(os.path.join(p1_dir, "testcase-p1.out"), 'w') as f:
        f.write("aaaaa\nccccc\nbbbbb\nddddd\n")
    
    # Expected final files (same as initial)
    create_index_file([5, 5, 5, 5], os.path.join(p1_dir, "expected_index"))
    create_note_file(["aaaaa", "bbbbb", "ccccc", "ddddd"], os.path.join(p1_dir, "expected_note.txt"))
    
    # ================= P2: Multiple Clients Update =================
    p2_dir = os.path.join(test_dir, "P2")
    os.makedirs(p2_dir)
    
    # Initial files
    create_index_file([3, 3, 3, 3], os.path.join(p2_dir, "index"))
    create_note_file(["xxx", "yyy", "zzz", "www"], os.path.join(p2_dir, "note.txt"))
    
    # Client 1 commands
    with open(os.path.join(p2_dir, "testcase-p2-1.in"), 'w') as f:
        f.write("update 0 AAA\n")
        f.write("update 2 CCC\n")
        f.write("exit\n")
    
    # Client 2 commands
    with open(os.path.join(p2_dir, "testcase-p2-2.in"), 'w') as f:
        f.write("update 1 BBB\n")
        f.write("update 3 DDD\n")
        f.write("exit\n")
    
    # Expected output
    with open(os.path.join(p2_dir, "testcase-p2.out"), 'w') as f:
        f.write("")  # Empty output expected for successful updates
    
    # Expected final files
    create_index_file([3, 3, 3, 3], os.path.join(p2_dir, "expected_index"))
    create_note_file(["AAA", "BBB", "CCC", "DDD"], os.path.join(p2_dir, "expected_note.txt"))
    
    # ================= P3: Multiple Servers Basic =================
    p3_dir = os.path.join(test_dir, "P3")
    os.makedirs(p3_dir)
    
    # Initial files
    create_index_file([4, 4, 4], os.path.join(p3_dir, "index"))
    create_note_file(["1111", "2222", "3333"], os.path.join(p3_dir, "note.txt"))
    
    # Server 1 client
    with open(os.path.join(p3_dir, "testcase-p3-1.in"), 'w') as f:
        f.write("read 0\n")
        f.write("update 1 XXXX\n")
        f.write("exit\n")
    
    # Server 2 client
    with open(os.path.join(p3_dir, "testcase-p3-2.in"), 'w') as f:
        f.write("read 2\n")
        f.write("update 0 YYYY\n")
        f.write("exit\n")
    
    # Expected output
    with open(os.path.join(p3_dir, "testcase-p3.out"), 'w') as f:
        f.write("1111\n3333\n")
    
    # Expected final files
    create_index_file([4, 4, 4], os.path.join(p3_dir, "expected_index"))
    create_note_file(["YYYY", "XXXX", "3333"], os.path.join(p3_dir, "expected_note.txt"))
    
    # ================= P4: Whole File Locking =================
    p4_dir = os.path.join(test_dir, "P4")
    os.makedirs(p4_dir)
    
    # Initial files - testing size-changing updates
    create_index_file([2, 2], os.path.join(p4_dir, "index"))
    create_note_file(["aa", "bb"], os.path.join(p4_dir, "note.txt"))
    
    # Server 1 client - updates paragraph 0 with longer content
    with open(os.path.join(p4_dir, "testcase-p4-1.in"), 'w') as f:
        f.write("update 0 longer_text\n")
        f.write("exit\n")
    
    # Server 2 client - updates paragraph 1 with longer content  
    with open(os.path.join(p4_dir, "testcase-p4-2.in"), 'w') as f:
        f.write("update 1 even_longer_text\n")
        f.write("exit\n")
    
    # Expected output
    with open(os.path.join(p4_dir, "testcase-p4.out"), 'w') as f:
        f.write("")
    
    # Expected final files (one update should complete before the other)
    # The exact order depends on locking, but both updates should be applied correctly
    create_index_file([11, 16], os.path.join(p4_dir, "expected_index"))
    create_note_file(["longer_text", "even_longer_text"], os.path.join(p4_dir, "expected_note.txt"))
    
    # ================= P5: Granular Locking =================
    p5_dir = os.path.join(test_dir, "P5")
    os.makedirs(p5_dir)
    
    # Initial files - complex scenario for granular locking
    create_index_file([3, 3, 3, 3, 3], os.path.join(p5_dir, "index"))
    create_note_file(["abc", "def", "ghi", "jkl", "mno"], os.path.join(p5_dir, "note.txt"))
    
    # Server 1 client - updates non-conflicting paragraphs
    with open(os.path.join(p5_dir, "testcase-p5-1.in"), 'w') as f:
        f.write("update 0 XXX\n")
        f.write("read 2\n")
        f.write("update 4 ZZZ\n")
        f.write("exit\n")
    
    # Server 2 client - updates and reads non-conflicting paragraphs  
    with open(os.path.join(p5_dir, "testcase-p5-2.in"), 'w') as f:
        f.write("read 1\n")
        f.write("update 3 YYY\n")
        f.write("read 0\n")
        f.write("exit\n")
    
    # Server 3 client - reads only
    with open(os.path.join(p5_dir, "testcase-p5-3.in"), 'w') as f:
        f.write("read 2\n")
        f.write("read 4\n")
        f.write("exit\n")
    
    # Expected output
    with open(os.path.join(p5_dir, "testcase-p5.out"), 'w') as f:
        f.write("ghi\ndef\nXXX\nghi\nmno\n")
    
    # Expected final files
    create_index_file([3, 3, 3, 3, 3], os.path.join(p5_dir, "expected_index"))
    create_note_file(["XXX", "def", "ghi", "YYY", "ZZZ"], os.path.join(p5_dir, "expected_note.txt"))
    
    print("Private test data generated successfully!")

if __name__ == '__main__':
    generate_test_data()
