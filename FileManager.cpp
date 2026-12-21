#include "FileManager.h"
#include <QFile>
#include <QCryptographicHash>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QDateTime>

// Read the whole file and return its SHA-256 hash as text
QString FileManager::hashFile(const QString& path) {
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) return "";

    QCryptographicHash hasher(QCryptographicHash::Sha256);
    hasher.addData(&file);           // reads the file piece by piece
    return QString::fromLatin1(hasher.result().toHex());
}

// Save the files list + Merkle Root into a JSON file
bool FileManager::saveSnapshot(const QString& jsonPath, const QList<FileEntry>& files,
                               const QString& merkleRoot) {
    QJsonArray array;
    for (const FileEntry& f : files) {
        QJsonObject obj;
        obj["name"] = f.name;
        obj["path"] = f.path;
        obj["hash"] = f.hash;
        array.append(obj);
    }

    QJsonObject snapshot;
    snapshot["createdAt"] = QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss");
    snapshot["merkleRoot"] = merkleRoot;
    snapshot["files"] = array;

    QFile file(jsonPath);
    if (!file.open(QIODevice::WriteOnly)) return false;
    file.write(QJsonDocument(snapshot).toJson());
    return true;
}

// Load the files list + Merkle Root from a JSON file
bool FileManager::loadSnapshot(const QString& jsonPath, QList<FileEntry>& files,
                               QString& merkleRoot) {
    QFile file(jsonPath);
    if (!file.open(QIODevice::ReadOnly)) return false;

    QJsonDocument doc = QJsonDocument::fromJson(file.readAll());
    if (!doc.isObject()) return false;

    QJsonObject snapshot = doc.object();
    merkleRoot = snapshot["merkleRoot"].toString();

    files.clear();
    QJsonArray array = snapshot["files"].toArray();
    for (int i = 0; i < array.size(); i++) {
        QJsonObject obj = array.at(i).toObject();
        FileEntry f;
        f.name = obj["name"].toString();
        f.path = obj["path"].toString();
        f.hash = obj["hash"].toString();
        files.append(f);
    }
    return true;
}
