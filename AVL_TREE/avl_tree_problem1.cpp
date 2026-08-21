// Usage: ./avl_tree <input-file> <output-file>
/*
run and compile
first comand-->ls
second comand->cd .\AVL_TREE
1st comand-->g++ -O2 -std=c++17 -Wall -o avl_tree avl_tree_problem1.cpp
2nd comand->.\avl_tree.exe testcase_avl.txt output_avl.txt
3rd comand-->Compare-Object (Get-Content output_avl.txt) (Get-Content expected_output_avl.txt)
*/
/*
when add git hub
git add .
git commit -m "description"
git push
*/
#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <chrono>
#include <algorithm>
using namespace std;
using Clock = chrono::steady_clock;
struct Node
{
    int key;
    int height;
    Node *left;
    Node *right;
    Node(int k) : key(k), height(1), left(nullptr), right(nullptr) {}
};
static inline int heightOf(Node *n)
{
    if (n != nullptr)
    {
        return n->height;
    }
    else
    {
        return 0;
    }
}
static inline int balanceFactor(Node *n)
{
    if (n != nullptr)
    {
        return heightOf(n->left) - heightOf(n->right);
    }
    else
    {
        return 0;
    }
}
static inline void updateHeight(Node *n)
{
    int leftH = heightOf(n->left);
    int rightH = heightOf(n->right);

    if (leftH > rightH)
    {
        n->height = 1 + leftH;
    }
    else
    {
        n->height = 1 + rightH;
    }
}

static Node *rotateRight(Node *y)
{
    Node *x = y->left;
    Node *T2 = x->right;
    x->right = y;
    y->left = T2;
    updateHeight(y);
    updateHeight(x);
    return x;
}

static Node *rotateLeft(Node *x)
{
    Node *y = x->right;
    Node *T2 = y->left;
    y->left = x;
    x->right = T2;
    updateHeight(x);
    updateHeight(y);
    return y;
}
static Node *fix(Node *node)
{
    if (!node)
        return nullptr;
    updateHeight(node);
    int bf = balanceFactor(node);

    if (bf > 1)
    {
        // Left-heavy:LL or LR.
        if (balanceFactor(node->left) < 0)
        {
            node->left = rotateLeft(node->left);//LR
        }
        node = rotateRight(node);
    }
    else if (bf < -1)
    {
        // Right-heavy:RR or RL.
        if (balanceFactor(node->right) > 0)
        {
            node->right = rotateRight(node->right);//RL
        }
        node = rotateLeft(node);
    }
    return node;
}

static Node *insertNode(Node *node, int key, bool &duplicate)
{
    if (!node)
        return new Node(key);
    if (key < node->key)
    {
        node->left = insertNode(node->left, key, duplicate);
    }
    else if (key > node->key)
    {
        node->right = insertNode(node->right, key, duplicate);
    }
    else
    {
        duplicate = true;
        return node;
    }
    return fix(node);
}

static Node *eraseNode(Node *node, int key, bool &found)
{
    if (!node)
        return nullptr;
    if (key < node->key)
    {
        node->left = eraseNode(node->left, key, found);
    }
    else if (key > node->key)
    {
        node->right = eraseNode(node->right, key, found);
    }
    else
    {
        found = true;
        if (!node->left || !node->right)
        {
            Node *child;
            if (node->left != nullptr)
            {
                child = node->left;
            }
            else
            {
                child = node->right;
            }
            delete node;
            return child;
        }
        else
        {
            Node *succ = node->right; // Two children
            while (succ->left)
                succ = succ->left;
            node->key = succ->key;
            bool dummy = false;
            node->right = eraseNode(node->right, succ->key, dummy);
        }
    }
    return fix(node);
}
static bool findKey(Node *node, int key)
{
    while (node)
    {
        if (key == node->key)
            return true;
        if (key < node->key)
        {
            node = node->left;
        }
        else
        {
            node = node->right;
        }
    }
    return false;
}
static void inorder(Node *node, vector<int> &out)
{
    if (!node)
        return;
    inorder(node->left, out);
    out.push_back(node->key);
    inorder(node->right, out);
}
static string printTree(Node *node)
{
    if (!node)
    {
        return "";
    }
    if (!node->left && !node->right)
    {
        return to_string(node->key);
    }
    return to_string(node->key) + "(" + printTree(node->left) + "," + printTree(node->right) + ")";
}
static void destroyTree(Node *node)
{
    if (!node)
    {
        return;
    }
    destroyTree(node->left);
    destroyTree(node->right);
    delete node;
}
struct Stat
{
    long long count = 0;
    long long totalNs = 0;
    void add(long long ns)
    {
        count++;
        totalNs += ns;
    }
};

int main(int argc, char *argv[])
{
    if (argc < 3)
    {
        cerr << "Usage: " << argv[0] << " <input-file> <output-file>" << endl;
        return 1;
    }

    ifstream in(argv[1]);
    ofstream out(argv[2]);
    if (!in)
    {
        cerr << "Cannot open input file: " << argv[1] << endl;
        return 1;
    }
    if (!out)
    {
        cerr << "Cannot open output file: " << argv[2] << endl;
        return 1;
    }

    Node *root = nullptr;
    Stat sInsert, sDelete, sFind, sTraverse;

    string line;
    while (getline(in, line))
    {
        if (line.empty())
            continue;
        istringstream iss(line);
        string cmd;
        iss >> cmd;
        if (cmd.empty())
            continue;

        if (cmd == "I")
        {
            int x;
            iss >> x;
            bool duplicate = false;
            auto t0 = Clock::now();
            root = insertNode(root, x, duplicate);
            auto t1 = Clock::now();
            sInsert.add(chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());

            if (duplicate)
                out << "duplicate\n";
            else
                out << printTree(root) << "\n";
        }
        else if (cmd == "D")
        {
            int x;
            iss >> x;
            bool found = false;
            auto t0 = Clock::now();
            root = eraseNode(root, x, found);
            auto t1 = Clock::now();
            sDelete.add(chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());

            if (found)
                out << printTree(root) << "\n";
            else
                out << "not found\n";
        }
        else if (cmd == "F")
        {
            int x;
            iss >> x;
            auto t0 = Clock::now();
            bool present = findKey(root, x);
            auto t1 = Clock::now();
            sFind.add(chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());

            out << (present ? "found" : "not found") << "\n";
        }
        else if (cmd == "T")
        {
            vector<int> keys;
            auto t0 = Clock::now();
            inorder(root, keys);
            auto t1 = Clock::now();
            sTraverse.add(chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());

            for (size_t i = 0; i < keys.size(); ++i)
            {
                if (i)
                    out << " ";
                out << keys[i];
            }
            out << "\n";
        }
    }

    destroyTree(root);
    in.close();
    out.close();
    auto printStat = [](const string &name, const Stat &s)
    {
        cout << name << "," << s.count << "," << s.totalNs << ",";
        if (s.count == 0)
            cout << "N/A";
        else
            cout << (s.totalNs / s.count);
        cout << "\n";
    };
    printStat("insert", sInsert);
    printStat("delete", sDelete);
    printStat("find", sFind);
    printStat("traverse", sTraverse);

    return 0;
}