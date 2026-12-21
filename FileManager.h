#ifndef FILEMANAGER_H
#define FILEMANAGER_H

#include <QString>
#include <QList>

// Information about one file in the table
struct FileEntry {
    QString name;
    QString path;
    QString hash;
};

// Everything that touches the disk: hashing files and saving/loading JSON
class FileManager {
public:
    static QString hashFile(const QString& path);   // returns "" if file can't be opened

    static bool saveSnapshot(const QString& jsonPath, const QList<FileEntry>& files,
                             const QString& merkleRoot);

    static bool loadSnapshot(const QString& jsonPath, QList<FileEntry>& files,
                             QString& merkleRoot);
};

#endif
