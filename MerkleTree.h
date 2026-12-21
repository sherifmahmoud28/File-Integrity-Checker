#ifndef MERKLETREE_H
#define MERKLETREE_H

#include <QString>
#include <QStringList>
#include <QList>

// One node of the Merkle Tree.
// A leaf node holds the hash of one file (index = file position).
// A parent node holds hash(left child hash + right child hash).
struct Node {
    QString hash;
    int index;      // file index for leaves, -1 for parent nodes
    Node* left;
    Node* right;

    Node(QString h, int i, Node* l = nullptr, Node* r = nullptr)
        : hash(h), index(i), left(l), right(r) {}
};

class MerkleTree {
public:
    MerkleTree();
    ~MerkleTree();

    void build(const QStringList& leafHashes);   // build tree from bottom to top
    QString rootHash() const;                    // the Merkle Root
    QStringList steps() const;                   // text of each level (for the log)
    QList<int> findChangedLeaves(const MerkleTree& other) const;
    void clear();                                // delete all nodes

    static QString sha256(const QString& text);

private:
    Node* root;
    QStringList buildSteps;

    void deleteTree(Node* node);
    void compare(Node* a, Node* b, QList<int>& changed) const;
};

#endif
