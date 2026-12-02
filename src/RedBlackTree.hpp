#ifndef RED_BLACK_TREE_HPP
#define RED_BLACK_TREE_HPP

#include <algorithm>
#include <iostream>
#include <string>
#include <vector>

// Node Red-Black Tree. Satu kunci bisa punya banyak padanan (values),
// contoh: "kecil" -> {"alus", "idi"}.
struct RBNode {
    std::string key;
    std::vector<std::string> values;
    bool red = true;
    RBNode *left = nullptr;
    RBNode *right = nullptr;
    RBNode *parent = nullptr;

    explicit RBNode(const std::string &k) : key(k) {}
};

class RedBlackTree {
public:
    RedBlackTree() = default;
    ~RedBlackTree() { destroy(root_); }
    RedBlackTree(const RedBlackTree &) = delete;
    RedBlackTree &operator=(const RedBlackTree &) = delete;

    int size() const { return size_; }

    // Return true jika pasangan (key, value) baru ditambahkan.
    // Jika key sudah ada, value baru digabung ke daftar padanan.
    bool insert(const std::string &key, const std::string &value) {
        RBNode *parent = nullptr;
        RBNode *cur = root_;

        while (cur) {
            parent = cur;
            int c = key.compare(cur->key);
            if (c < 0) {
                cur = cur->left;
            } else if (c > 0) {
                cur = cur->right;
            } else {
                if (std::find(cur->values.begin(), cur->values.end(), value) != cur->values.end())
                    return false;
                cur->values.push_back(value);
                return true;
            }
        }

        RBNode *n = new RBNode(key);
        n->values.push_back(value);
        n->parent = parent;

        if (!parent)
            root_ = n;
        else if (key < parent->key)
            parent->left = n;
        else
            parent->right = n;

        ++size_;
        fixInsert(n);
        return true;
    }

    const RBNode *find(const std::string &key) const {
        const RBNode *cur = root_;
        while (cur) {
            int c = key.compare(cur->key);
            if (c < 0)
                cur = cur->left;
            else if (c > 0)
                cur = cur->right;
            else
                return cur;
        }
        return nullptr;
    }

    // Kumpulkan semua node yang kuncinya berawalan prefix (urut abjad).
    std::vector<const RBNode *> prefixSearch(const std::string &prefix, size_t limit) const {
        std::vector<const RBNode *> out;
        collectPrefix(root_, prefix, out, limit);
        return out;
    }

    // Semua node secara in-order (urut abjad).
    std::vector<const RBNode *> inOrder() const {
        std::vector<const RBNode *> out;
        collectAll(root_, out);
        return out;
    }

    int height() const { return heightOf(root_); }

    // Cek sifat Red-Black: akar hitam, tidak ada merah-merah berurutan,
    // dan jumlah node hitam sama di semua jalur.
    bool isValid() const {
        if (!root_) return true;
        if (root_->red) return false;
        return checkNode(root_) >= 0;
    }

    // Cetak pohon (sisi kanan di atas). Hanya ASCII supaya aman di terminal MSYS.
    void printTree(int maxDepth) const {
        if (!root_) {
            std::cout << "(pohon kosong)\n";
            return;
        }
        printNode(root_, "", true, 0, maxDepth);
    }

private:
    RBNode *root_ = nullptr;
    int size_ = 0;

    static void destroy(RBNode *n) {
        if (!n) return;
        destroy(n->left);
        destroy(n->right);
        delete n;
    }

    void rotateLeft(RBNode *x) {
        RBNode *y = x->right;
        x->right = y->left;
        if (y->left) y->left->parent = x;

        y->parent = x->parent;
        if (!x->parent)
            root_ = y;
        else if (x == x->parent->left)
            x->parent->left = y;
        else
            x->parent->right = y;

        y->left = x;
        x->parent = y;
    }

    void rotateRight(RBNode *x) {
        RBNode *y = x->left;
        x->left = y->right;
        if (y->right) y->right->parent = x;

        y->parent = x->parent;
        if (!x->parent)
            root_ = y;
        else if (x == x->parent->right)
            x->parent->right = y;
        else
            x->parent->left = y;

        y->right = x;
        x->parent = y;
    }

    void fixInsert(RBNode *z) {
        while (z != root_ && z->parent->red) {
            RBNode *p = z->parent;
            RBNode *g = p->parent; // pasti ada: parent merah bukan akar
            if (p == g->left) {
                RBNode *uncle = g->right;
                if (uncle && uncle->red) {
                    p->red = false;
                    uncle->red = false;
                    g->red = true;
                    z = g;
                } else {
                    if (z == p->right) {
                        z = p;
                        rotateLeft(z);
                        p = z->parent;
                    }
                    p->red = false;
                    g->red = true;
                    rotateRight(g);
                }
            } else {
                RBNode *uncle = g->left;
                if (uncle && uncle->red) {
                    p->red = false;
                    uncle->red = false;
                    g->red = true;
                    z = g;
                } else {
                    if (z == p->left) {
                        z = p;
                        rotateRight(z);
                        p = z->parent;
                    }
                    p->red = false;
                    g->red = true;
                    rotateLeft(g);
                }
            }
        }
        root_->red = false;
    }

    static bool startsWith(const std::string &s, const std::string &p) {
        return s.size() >= p.size() && s.compare(0, p.size(), p) == 0;
    }

    static void collectPrefix(const RBNode *n, const std::string &p,
                              std::vector<const RBNode *> &out, size_t limit) {
        if (!n || out.size() >= limit) return;

        // Kunci berawalan p bersambung di urutan in-order, jadi cabang bisa dipangkas.
        if (n->key > p) collectPrefix(n->left, p, out, limit);

        bool match = startsWith(n->key, p);
        if (match && out.size() < limit) out.push_back(n);

        if (match || n->key < p) collectPrefix(n->right, p, out, limit);
    }

    static void collectAll(const RBNode *n, std::vector<const RBNode *> &out) {
        if (!n) return;
        collectAll(n->left, out);
        out.push_back(n);
        collectAll(n->right, out);
    }

    static int heightOf(const RBNode *n) {
        if (!n) return 0;
        return 1 + std::max(heightOf(n->left), heightOf(n->right));
    }

    // Return black-height, atau -1 jika melanggar aturan.
    static int checkNode(const RBNode *n) {
        if (!n) return 1;
        if (n->red && ((n->left && n->left->red) || (n->right && n->right->red)))
            return -1;
        int l = checkNode(n->left);
        int r = checkNode(n->right);
        if (l < 0 || r < 0 || l != r) return -1;
        return l + (n->red ? 0 : 1);
    }

    static void printNode(const RBNode *n, const std::string &prefix, bool isTail,
                          int depth, int maxDepth) {
        if (!n) return;
        std::cout << prefix << (isTail ? "`-- " : "|-- ") << n->key
                  << (n->red ? " [R]" : " [B]") << "\n";

        std::string childPrefix = prefix + (isTail ? "    " : "|   ");
        if (depth >= maxDepth) {
            if (n->left || n->right) std::cout << childPrefix << "...\n";
            return;
        }

        if (n->right && n->left) {
            printNode(n->right, childPrefix, false, depth + 1, maxDepth);
            printNode(n->left, childPrefix, true, depth + 1, maxDepth);
        } else if (n->right) {
            printNode(n->right, childPrefix, true, depth + 1, maxDepth);
        } else if (n->left) {
            printNode(n->left, childPrefix, true, depth + 1, maxDepth);
        }
    }
};

#endif
