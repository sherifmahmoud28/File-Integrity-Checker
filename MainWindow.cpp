#include "MainWindow.h"
#include <QPushButton>
#include <QLabel>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QFileDialog>
#include <QFileInfo>
#include <QMessageBox>
#include <QTime>

const QColor okColor(200, 255, 200);
const QColor badColor(255, 200, 200);

// ---------------- Build the window ----------------
MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent) {
    QPushButton* addBtn    = new QPushButton("Add Files");
    QPushButton* removeBtn = new QPushButton("Remove Selected File");
    QPushButton* buildBtn  = new QPushButton("Build && Save Snapshot");
    QPushButton* verifyBtn = new QPushButton("Verify Snapshot");

    QHBoxLayout* buttons = new QHBoxLayout;
    buttons->addWidget(addBtn);
    buttons->addWidget(removeBtn);
    buttons->addWidget(buildBtn);
    buttons->addWidget(verifyBtn);

    table = new QTableWidget(0, 3);
    table->setHorizontalHeaderLabels({"File Name", "Path", "SHA-256 Hash"});
    table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);

    rootBox = new QLineEdit;
    rootBox->setReadOnly(true);
    rootBox->setPlaceholderText("Press 'Build & Save Snapshot' to calculate the Merkle Root");

    logBox = new QTextEdit;
    logBox->setReadOnly(true);

    QWidget* central = new QWidget;
    QVBoxLayout* layout = new QVBoxLayout(central);
    layout->addLayout(buttons);
    layout->addWidget(new QLabel("<b>Files</b>"));
    layout->addWidget(table, 3);
    layout->addWidget(new QLabel("<b>Merkle Root</b>"));
    layout->addWidget(rootBox);
    layout->addWidget(new QLabel("<b>Activity Log</b>"));
    layout->addWidget(logBox, 2);
    setCentralWidget(central);

    setWindowTitle("File Integrity Checker - Merkle Tree");
    resize(1000, 650);

    // connect every button to its function
    connect(addBtn, &QPushButton::clicked, this, &MainWindow::addFiles);
    connect(removeBtn, &QPushButton::clicked, this, &MainWindow::removeSelectedFile);
    connect(buildBtn, &QPushButton::clicked, this, &MainWindow::buildAndSave);
    connect(verifyBtn, &QPushButton::clicked, this, &MainWindow::verifySnapshot);

    log("Application started. Add some files to begin.");
}

// ---------------- Buttons ----------------
void MainWindow::addFiles() {
    QStringList paths = QFileDialog::getOpenFileNames(this, "Choose files");
    for (const QString& path : paths) {
        bool exists = false;
        for (const FileEntry& f : files)
            if (f.path == path) exists = true;
        if (exists) { log("Skipped (already added): " + path); continue; }

        QString hash = FileManager::hashFile(path);
        if (hash.isEmpty()) { log("ERROR: cannot read " + path); continue; }

        FileEntry entry{QFileInfo(path).fileName(), path, hash};
        files.append(entry);
        log("Added: " + path);
    }
    rootBox->clear();       // list changed -> old root is not valid anymore
    refreshTable();
}

void MainWindow::removeSelectedFile() {
    int row = table->currentRow();
    if (row < 0) {
        QMessageBox::warning(this, "Remove", "Please select a file in the table first.");
        return;
    }
    log("Removed: " + files[row].path);
    files.removeAt(row);
    rootBox->clear();
    refreshTable();
}

void MainWindow::buildAndSave() {
    if (files.isEmpty()) {
        QMessageBox::warning(this, "Build", "Add at least one file first.");
        return;
    }

    // 1) hash every file again (it may have changed since it was added)
    QStringList hashes;
    for (FileEntry& f : files) {
        f.hash = FileManager::hashFile(f.path);
        if (f.hash.isEmpty()) {
            QMessageBox::critical(this, "Build", "Cannot read file:\n" + f.path);
            return;
        }
        hashes.append(f.hash);
    }
    refreshTable();

    // 2) build the Merkle Tree
    tree.build(hashes);
    rootBox->setText(tree.rootHash());
    log("Merkle Tree built from " + QString::number(files.size()) + " files:");
    for (const QString& step : tree.steps()) log("    " + step);
    log("Merkle Root = " + tree.rootHash());

    // 3) save the snapshot to a JSON file
    QString jsonPath = QFileDialog::getSaveFileName(this, "Save Snapshot", "snapshot.json",
                                                    "JSON files (*.json)");
    if (jsonPath.isEmpty()) { log("Save cancelled."); return; }

    if (FileManager::saveSnapshot(jsonPath, files, tree.rootHash())) {
        log("SUCCESS: snapshot saved to " + jsonPath);
        QMessageBox::information(this, "Saved", "Snapshot saved successfully.");
    } else {
        log("ERROR: could not save " + jsonPath);
        QMessageBox::critical(this, "Error", "Could not save the snapshot file.");
    }
}

void MainWindow::verifySnapshot() {
    QString jsonPath = QFileDialog::getOpenFileName(this, "Open Snapshot", "",
                                                    "JSON files (*.json)");
    if (jsonPath.isEmpty()) return;

    // 1) load the old snapshot
    QList<FileEntry> saved;
    QString savedRoot;
    if (!FileManager::loadSnapshot(jsonPath, saved, savedRoot)) {
        log("ERROR: could not read " + jsonPath);
        QMessageBox::critical(this, "Error", "Could not read the snapshot file.");
        return;
    }
    log("Verifying snapshot: " + jsonPath);

    // 2) old hashes (from JSON) and new hashes (from the files now)
    QStringList oldHashes, newHashes;
    for (const FileEntry& f : saved) {
        oldHashes.append(f.hash);
        QString h = FileManager::hashFile(f.path);
        newHashes.append(h.isEmpty() ? "FILE MISSING" : h);
    }

    // 3) build two trees: the old one and the current one
    MerkleTree oldTree, newTree;
    oldTree.build(oldHashes);
    newTree.build(newHashes);

    if (oldTree.rootHash() != savedRoot) {
        log("FAILED: the snapshot JSON file itself was edited!");
        QMessageBox::critical(this, "Verify", "The snapshot file is corrupted or was edited.");
        return;
    }

    // show the snapshot files with their CURRENT hashes
    files = saved;
    for (int i = 0; i < files.size(); i++) files[i].hash = newHashes[i];
    refreshTable();
    rootBox->setText(newTree.rootHash());
    log("Saved root:   " + savedRoot);
    log("Current root: " + newTree.rootHash());

    // 4) compare the roots
    if (newTree.rootHash() == savedRoot) {
        for (int i = 0; i < files.size(); i++) colorRow(i, okColor);
        log("SUCCESS: all files are unchanged.");
        QMessageBox::information(this, "Verify", "All files are OK. Nothing was changed.");
        return;
    }

    // 5) roots are different -> go down the tree to find which files changed
    QList<int> changed = newTree.findChangedLeaves(oldTree);
    QString names;
    for (int i : changed) {
        colorRow(i, badColor);
        QString reason = (newHashes[i] == "FILE MISSING") ? "missing" : "modified";
        log("FAILED: " + files[i].name + " was " + reason);
        names += files[i].name + " (" + reason + ")\n";
    }
    QMessageBox::warning(this, "Verify", "Integrity check FAILED!\nChanged files:\n" + names);
}

// ---------------- Helpers ----------------
void MainWindow::refreshTable() {
    table->setRowCount(files.size());
    for (int i = 0; i < files.size(); i++) {
        table->setItem(i, 0, new QTableWidgetItem(files[i].name));
        table->setItem(i, 1, new QTableWidgetItem(files[i].path));
        table->setItem(i, 2, new QTableWidgetItem(files[i].hash));
    }
}

void MainWindow::colorRow(int row, QColor color) {
    for (int c = 0; c < table->columnCount(); c++)
        table->item(row, c)->setBackground(color);
}

void MainWindow::log(const QString& message) {
    logBox->append("[" + QTime::currentTime().toString("hh:mm:ss") + "] " + message);
}
