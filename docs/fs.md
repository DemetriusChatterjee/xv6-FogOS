# Lab 10: File Systems - Complete Answers

## The Disk

### (1.) What device file represents the root (`/`) partition?

**Command:**
```bash
df -H
```

**Result:**
```
/dev/nvme0n1p1                   35G   24G   11G  70% /
```

**Answer:** `/dev/nvme0n1p1`

---

### (2.) What is the output of `ls -l` on this file? What is different about this file compared to most?

**Command:**
```bash
ls -l /dev/nvme0n1p1
```

**Result:**
```
brw-rw---- 1 root disk 259, 1 Nov 18 08:33 /dev/nvme0n1p1
```

**Answer:** The file starts with `b`, indicating it is a block device rather than a regular file. It has device numbers `259, 1` (major and minor device numbers) instead of a file size. Regular files start with `-` and show a byte size.

---

### (3.) How big is this file, in megabytes? How long did it take to write this file to the disk?

**Command:**
```bash
dd if=/dev/zero of=./my-disk bs=1048576 count=100
```

**Result:**
```
100+0 records in
100+0 records out
104857600 bytes (105 MB, 100 MiB) copied, 0.0885792 s, 1.2 GB/s
```

**Answer:** The file is 105 MB in size. It took 0.0885792 seconds to write.

---

### (4.) How many inodes are created by this process?

**Command:**
```bash
mkfs.ext4 ./my-disk
```

**Result:**
```
mke2fs 1.46.5 (30-Dec-2021)
Discarding device blocks: done                            
Creating filesystem with 102400 1k blocks and 25584 inodes
Filesystem UUID: 936ce155-692c-46ea-bddc-f2e986c36b7e
Superblock backups stored on blocks: 
	8193, 24577, 40961, 57345, 73729
Allocating group tables: done                            
Writing inode tables: done                            
Creating journal (4096 blocks): done
Writing superblocks and filesystem accounting information: done
```

**Answer:** 25584 inodes are created.

---

### (5.) How much free space does the disk have, expressed as a percentage?

**Command:**
```bash
tune2fs -l ./my-disk
```

**Result:**
```
tune2fs 1.46.5 (30-Dec-2021)
Filesystem volume name:   <none>
Last mounted on:          <not available>
Filesystem UUID:          936ce155-692c-46ea-bddc-f2e986c36b7e
Filesystem magic number:  0xEF53
Filesystem revision #:    1 (dynamic)
Filesystem features:      has_journal ext_attr resize_inode dir_index filetype extent 64bit flex_bg sparse_super large_file huge_file dir_nlink extra_isize metadata_csum
Filesystem flags:         signed_directory_hash 
Default mount options:    user_xattr acl
Filesystem state:         clean
Errors behavior:          Continue
Filesystem OS type:       Linux
Inode count:              25584
Block count:              102400
Reserved block count:     5120
Overhead clusters:        12067
Free blocks:              90319
Free inodes:              25573
First block:              1
Block size:               1024
Fragment size:            1024
Group descriptor size:    64
Reserved GDT blocks:      256
Blocks per group:         8192
Fragments per group:      8192
Inodes per group:         1968
Inode blocks per group:   492
Flex block group size:    16
Filesystem created:       Wed Dec  3 08:27:46 2025
Last mount time:          n/a
Last write time:          Wed Dec  3 08:27:46 2025
Mount count:              0
Maximum mount count:      -1
Last checked:             Wed Dec  3 08:27:46 2025
Check interval:           0 (<none>)
Lifetime writes:          279 kB
Reserved blocks uid:      0 (user root)
Reserved blocks gid:      0 (group root)
First inode:              11
Inode size:	          256
Required extra isize:     32
Desired extra isize:      32
Journal inode:            8
Default directory hash:   half_md4
Directory Hash Seed:      4b3020fd-528f-4caa-97e8-b072b3794b2d
Journal backup:           inode blocks
Checksum type:            crc32c
Checksum:                 0xb2a48bc1
```

**Answer:** 88.21% free space (90319 free blocks / 102400 total blocks × 100)

---

### (6.) Using `debugfs`, how many files and directories exist in the file system, and what are they named?

**Commands:**
```bash
debugfs ./my-disk
ls -l /
quit
```

**Result:**
```
debugfs 1.46.5 (30-Dec-2021)
debugfs:  ls -l /
      2   40755 (2)      0      0    1024  3-Dec-2025 08:27 .
      2   40755 (2)      0      0    1024  3-Dec-2025 08:27 ..
     11   40700 (2)      0      0   12288  3-Dec-2025 08:27 lost+found
debugfs:  quit
```

**Answer:** There are 3 items in the filesystem: "." (inode 2), ".." (inode 2), and "lost+found" (inode 11).

---

## Manipulating The File System

### (7.) What is the output of `cat whoami.txt` and `ls -l`? What difference does the `umask` command make?

**Commands:**
```bash
mkdir fs && cd fs
touch fileA
umask 000
touch fileB
umask 777
touch fileC
umask 077
whoami | md5sum > whoami.txt
ls -l
cat whoami.txt
```

**Result:**
```
total 4
-rw-r--r-- 1 dchatterjee3 students  0 Dec  3 08:31 fileA
-rw-rw-rw- 1 dchatterjee3 students  0 Dec  3 08:31 fileB
---------- 1 dchatterjee3 students  0 Dec  3 08:31 fileC
-rw------- 1 dchatterjee3 students 36 Dec  3 08:31 whoami.txt
04089898c0b32375fca3b79c5150e0a6
```

**Answer:** The umask command specifies which permission bits to turn OFF from the default file permissions (666). fileA has default permissions (rw-r--r--). With umask 000, fileB gets all read/write bits enabled (rw-rw-rw-). With umask 777, fileC has all bits turned off (----------). The whoami.txt file shows rw------- because umask 077 was set before creating it.

---

### (8.) What `umask` command would set the default permissions for files to `------r--` ?

**Command:**
```bash
umask 662
touch testfile
ls -l testfile
```

**Result:**
```
-------r-- 1 dchatterjee3 students 0 Dec  3 08:33 testfile
```

**Answer:** `umask 662`

---

### (9.) What inode number is associated with fileB?

**Command:**
```bash
ls -li
```

**Result:**
```
total 4
18387830563 -rw-r--r-- 1 dchatterjee3 students  0 Dec  3 08:31 fileA
18387830564 -rw-rw-rw- 1 dchatterjee3 students  0 Dec  3 08:31 fileB
18387830565 ---------- 1 dchatterjee3 students  0 Dec  3 08:31 fileC
18387830566 -rw------- 1 dchatterjee3 students 36 Dec  3 08:31 whoami.txt
```

**Answer:** The inode number for fileB is 18387830564.

---

### (10.) Explain how `ls` lists a directory by examining xv6 source code

**Answer:** A directory in xv6 is a file containing a sequence of dirent structures, where each dirent is a 16-byte entry consisting of an inode number (ushort) and a filename (14 characters). The `ls` command works by: (1) opening the directory path as a regular file, (2) checking with fstat() that it is a directory type, (3) sequentially reading the file in chunks of sizeof(struct dirent), (4) skipping entries where the inode number is 0 (unused entries), (5) for valid entries, calling stat() on each file to get its metadata (type, inode, size), and (6) printing the formatted information. For example, a directory's data blocks might contain entries like: {inum: 1, name: "."}, {inum: 1, name: ".."}, {inum: 11, name: "lost+found"}, with each entry occupying 16 bytes and the directory size determining how many entries exist.


