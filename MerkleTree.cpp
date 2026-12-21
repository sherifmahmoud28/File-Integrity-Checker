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

// Compare this tree with another tree (same number of leaves)
// and return the indexes of the leaves that are different.
QList<int> MerkleTree::findChangedLeaves(const MerkleTree& other) const {
    QList<int> changed;
    compare(root, other.root, changed);
    return changed;
}

// Recursive: if two hashes are equal, everything under them is equal -> stop.
// If they are different, go down to the children until we reach the leaf.
void MerkleTree::compare(Node* a, Node* b, QList<int>& changed) const {
    if (a == nullptr || b == nullptr) return;
    if (a->hash == b->hash) return;

    if (a->left == nullptr) {           // a leaf -> this file was changed
        changed.append(a->index);
        return;
    }
    compare(a->left, b->left, changed);
    compare(a->right, b->right, changed);
}

void MerkleTree::clear() {
    deleteTree(root);
    root = nullptr;
    buildSteps.clear();
}

// Post-order delete: children first, then the node itself.
void MerkleTree::deleteTree(Node* node) {
    if (node == nullptr) return;
    deleteTree(node->left);
    deleteTree(node->right);
    delete node;
}
