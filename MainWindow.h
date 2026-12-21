#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QTableWidget>
#include <QLineEdit>
#include <QTextEdit>
#include <QColor>
#include "FileManager.h"
#include "MerkleTree.h"

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    MainWindow(QWidget* parent = nullptr);

private slots:
    void addFiles();
    void removeSelectedFile();
    void buildAndSave();
    void verifySnapshot();

private:
    QTableWidget* table;
    QLineEdit* rootBox;
    QTextEdit* logBox;

    QList<FileEntry> files;   // the files shown in the table
    MerkleTree tree;          // our data structure

    void refreshTable();
    void colorRow(int row, QColor color);
    void log(const QString& message);
};

#endif
