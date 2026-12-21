#include "MerkleTree.h"
#include <QCryptographicHash>

MerkleTree::MerkleTree() : root(nullptr) {}

MerkleTree::~MerkleTree() { clear(); }

QString MerkleTree::sha256(const QString& text) {
    QByteArray result = QCryptographicHash::hash(text.toUtf8(), QCryptographicHash::Sha256);
    return QString::fromLatin1(result.toHex());   // 64 hex characters
}

// Build the tree level by level, from the leaves up to the root.
void MerkleTree::build(const QStringList& leafHashes) {
    clear();

    // Level 0: one leaf node for every file
    QList<Node*> level;
    for (int i = 0; i < leafHashes.size(); i++)
        level.append(new Node(leafHashes[i], i));

    int levelNumber = 0;
    while (level.size() > 0) {
        // save this level as text so the user can see the steps
        QString line = "Level " + QString::number(levelNumber) + ": ";
        for (Node* n : level) line += n->hash.left(8) + "  ";
        buildSteps.append(line);

        if (level.size() == 1) break;   // only one node left -> it is the root

        // make the next level: every 2 nodes become 1 parent
        QList<Node*> next;
        for (int i = 0; i < level.size(); i += 2) {
            if (i + 1 < level.size()) {
                QString parentHash = sha256(level[i]->hash + level[i + 1]->hash);
                next.append(new Node(parentHash, -1, level[i], level[i + 1]));
            } else {
                next.append(level[i]);  // odd node: moves up as it is
            }
        }
        level = next;
        levelNumber++;
    }

    root = level.isEmpty() ? nullptr : level[0];
}

QString MerkleTree::rootHash() const {
    return root ? root->hash : "";
}

QStringList MerkleTree::steps() const {
    return buildSteps;
}

