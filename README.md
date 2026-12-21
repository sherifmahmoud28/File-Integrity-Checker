# File Integrity Checker / Mini Blockchain using Merkle Tree

A C++ / Qt 6 desktop application that takes a "snapshot" of some files and later tells you
if any of them was **modified or deleted**, and **which one**.

- **Data Structure:** Merkle Tree (implemented from scratch, with `Node*` pointers)
- **Hashing:** SHA-256
- **Files:** snapshots are saved to / loaded from **JSON** files
- **GUI:** Qt 6 Widgets

---

## Team

| Member | Branch | Responsibility |
|--------|--------|----------------|
| Hussein | `hussein-merkle-build` | Merkle Tree construction: `MerkleTree.h`, `sha256`, `build`, `rootHash`, `steps` |
| Tadros | `tadros-change-detection` | Change detection: `findChangedLeaves`, `compare`, `deleteTree`, `verifySnapshot` |
| Sherif | `sherif-file-manager` | File hashing & JSON storage: `FileManager`, `buildAndSave`, `main.cpp`, `CMakeLists.txt` |
| Ahmed | `ahmed-gui` | Graphical User Interface: `MainWindow` window, buttons, table and log |

---

## 1. Project files

| File | Purpose |
|------|---------|
| `main.cpp` | Starts the Qt application and shows the main window. |
| `MerkleTree.h / .cpp` | **The data structure.** `Node` struct + `MerkleTree` class: build the tree, get the root, compare two trees to find changed leaves, delete the tree. |
| `FileManager.h / .cpp` | Everything that touches the disk: SHA-256 of a file, save snapshot to JSON, load snapshot from JSON. |
| `MainWindow.h / .cpp` | The GUI: buttons, table, Merkle Root box, activity log, and what every button does. |
| `CMakeLists.txt` | Tells CMake / Qt Creator how to compile the project. |

How they connect:

```
main.cpp ──► MainWindow ──► FileManager  (hash files, read/write JSON)
                      └───► MerkleTree   (build tree, root, compare)
```

---

## 2. The ideas (simple explanation)

### What is SHA-256?
A **hash function**: you give it any data (a file, a text) and it gives back a
"fingerprint" of **64 hex characters** (256 bits).

- Same data → always the **same** hash.
- Change even **one letter** → a **completely different** hash.
- You can't get the data back from the hash, and it's practically impossible to find two
  different files with the same hash.

So instead of comparing whole files, we only compare their hashes.

Inside, SHA-256 splits the data into 512-bit blocks and mixes each block many times
(64 rounds of bit shifts, XOR and additions) into 8 numbers; those 8 numbers at the end are
the hash. In this project we use Qt's ready SHA-256 function (`QCryptographicHash`);
the **Merkle Tree itself** is written by us.

### What is a Merkle Tree?
A **binary tree of hashes**:

- **Leaf node** = the hash of one file (bottom level).
- **Parent node** = `SHA256(leftChild.hash + rightChild.hash)`.
- **Merkle Root** = the single node at the top. It represents **all** the files together.
  If any file changes, its leaf changes, then its parent, then … up to the root.

Example with 4 files:

```
                 Root = H(H12 + H34)
                /                   \
        H12 = H(H1+H2)         H34 = H(H3+H4)
         /        \              /        \
       H1         H2           H3         H4      <- leaves
     file1      file2        file3      file4
```

If there is an **odd** number of nodes in a level, the last node goes up to the next level
as it is (3 files → `H12` and `H3`, then Root = `H(H12 + H3)`).

### How the tree is built step by step (`MerkleTree::build`)
1. Make one **leaf node** for every file hash → this is level 0.
2. Take the nodes **two by two**; for each pair make a parent with
   `hash = SHA256(left + right)`. An odd last node is moved up alone.
3. The parents become the new level. Repeat step 2.
4. Stop when only **one** node is left → that is the **root**.

The program prints every level in the Activity Log so you can see this happen.

### How modifications are detected and located
1. **Build & Save:** hash every file, build the tree, save the file list + hashes + root in a JSON file.
2. **Verify:** load the JSON, hash the files **again** now, build a tree from the old hashes
   and a tree from the new hashes.
3. Compare the two **roots**:
   - Same root → nothing changed (one comparison is enough!).
   - Different root → go **down** both trees together (`MerkleTree::compare`, recursive):
     - if two nodes have the same hash → that whole part is OK, **skip it**;
     - if different → go to their children;
     - when we reach a leaf → that file was **changed** (or deleted).

So we don't check every file one by one; we only follow the branches that are different.
For `n` files the tree has about `log2(n)` levels.

Extra check: when verifying, the program also rebuilds the root from the hashes inside the
JSON. If it doesn't match the saved root, the JSON file itself was edited.

### Why is it called "Mini Blockchain"?
Blockchains (like Bitcoin) put all the transactions of a block into a Merkle Tree and store
only the root in the block header. Changing one transaction changes the root, so tampering is
detected. We do the same thing with files.

---

## 3. Data structure operations and complexity

| Operation | Function | Time |
|-----------|----------|------|
| Build tree from `n` hashes | `build()` | O(n) — about 2n nodes |
| Get root | `rootHash()` | O(1) |
| Compare two trees, `k` changed files | `findChangedLeaves()` | O(k · log n) (O(1) if nothing changed) |
| Delete tree | `clear()` / destructor (post-order) | O(n) |

---

## 4. Snapshot JSON format

```json
{
    "createdAt": "2026-12-21 14:30:00",
    "merkleRoot": "9f86d081884c7d65...",
    "files": [
        { "name": "a.txt", "path": "C:/test/a.txt", "hash": "2cf24dba5fb0a30e..." },
        { "name": "b.txt", "path": "C:/test/b.txt", "hash": "486ea46224d1bb4f..." }
    ]
}
```

---

## 5. How to install and run (Windows)

### Option A: Qt Creator

1. Download the **Qt Online Installer** from <https://www.qt.io/download-qt-installer>
   (create a free Qt account when it asks).
2. In the installer choose: **Qt 6.x → MinGW 64-bit**, and under *Developer and Designer
   Tools* make sure **Qt Creator**, **CMake**, **Ninja** and **MinGW** are checked.
3. Open **Qt Creator** → **File → Open File or Project…** → choose `CMakeLists.txt`
   in this folder.
4. Choose the **Desktop Qt 6.x MinGW 64-bit** kit → **Configure Project**.
5. Press the green **Run** button (or `Ctrl+R`). The window opens.

### Option B: Visual Studio 2022 / 2026

Visual Studio uses the **MSVC** compiler, so it needs the MSVC version of Qt
(the MinGW version only works with Qt Creator).

1. Open **Visual Studio Installer** → **Modify** → check
   **Desktop development with C++** → **Modify** (install).
2. Open `C:\Qt\MaintenanceTool.exe` → **Add or remove components** →
   **Qt → Qt 6.12.1** → check **MSVC 2022 64-bit** → install.
3. Open Visual Studio → **Open a local folder** → choose the `MerkleIntegrityChecker` folder
   (the one that contains `CMakeLists.txt`). Visual Studio reads the CMake file by itself.
4. Wait until the Output window says **CMake generation finished**.
5. At the top, choose **MerkleIntegrityChecker.exe** as the startup item → press the green
   **▶** button (or `F5`).

`CMakeLists.txt` finds Qt in `C:/Qt` automatically and copies the Qt DLLs next to the `.exe`
after every build, so nothing else must be configured.

---

## 6. How to test it (demo)

1. Make a folder with 3–4 small `.txt` files.
2. **Add Files** → select them. Their SHA-256 hashes appear in the table.
3. **Build & Save Snapshot** → the Merkle Root appears and the log shows every tree level.
   Save as `snapshot.json`.
4. **Verify Snapshot** → choose `snapshot.json` → all rows **green**, "All files are OK".
5. Open one text file, change one letter, save it.
6. **Verify Snapshot** again → that row is **red**, the log and message say which file changed.
7. Delete or rename a file and verify again → it is reported as **missing**.
