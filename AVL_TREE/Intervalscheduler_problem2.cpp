// Usage: ./interval_scheduler <input-file> <output-file>
/*
comands for run
1)compile
g++ -O2 -std=c++17 -Wall -o interval_scheduler Intervalscheduler_problem2.cpp
2)Run the basic test
.\interval_scheduler.exe testcase_basic_interval.txt output_basic.txt
3. Check it against expected output
Compare-Object (Get-Content output_basic.txt) (Get-Content expected_output_interval_basic.txt)
4. Run the edge-case test
.\interval_scheduler.exe testcase_edge_interval.txt output_edge.txt
5. Check it
Compare-Object (Get-Content output_edge.txt) (Get-Content expected_output_interval_edge.txt)
6. Run the large test
.\interval_scheduler.exe testcase_large_interval.txt output_large.txt
Compare-Object (Get-Content output_large.txt) (Get-Content expected_output_interval_large.txt)

*/
#include <bits/stdc++.h>
#include <chrono>
using namespace std;
using Clock = chrono::steady_clock;
struct Node
{
    int id;
    int s, e;
    int height;
    long long maxEnd; // long long so we can safely use LLONG_MIN as -infinity
    Node *left;
    Node *right;
    Node(int id_, int s_, int e_) : id(id_), s(s_), e(e_), height(1), maxEnd(e_), left(nullptr), right(nullptr) {}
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
static inline long long maxEndOf(Node *n)
{
    if (n != nullptr)
    {
        return n->maxEnd;
    }
    else
    {
        return LLONG_MIN;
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

static inline void refresh(Node *n)
{
    n->height = 1 + max(heightOf(n->left), heightOf(n->right));
    n->maxEnd = max((long long)n->e, max(maxEndOf(n->left), maxEndOf(n->right)));
}
static inline bool less_key(int s1, int id1, int s2, int id2)
{
    if (s1 != s2)
    {
        return s1 < s2;
    }
    else
    {
        return id1 < id2;
    }
}

static Node *rotateRight(Node *y)
{
    Node *x = y->left;
    Node *T2 = x->right;
    x->right = y;
    y->left = T2;
    refresh(y);
    refresh(x);
    return x;
}

static Node *rotateLeft(Node *x)
{
    Node *y = x->right;
    Node *T2 = y->left;
    y->left = x;
    x->right = T2;
    refresh(x);
    refresh(y);
    return y;
}

static Node *fix(Node *node)
{
    if (!node)
        return nullptr;
    refresh(node);
    int bf = balanceFactor(node);

    if (bf > 1)
    {
        // Left-heavy:LL or LR.
        if (balanceFactor(node->left) < 0)
        {
            node->left = rotateLeft(node->left); // LR
        }
        node = rotateRight(node);
    }
    else if (bf < -1)
    {
        // Right-heavy:RR or RL.
        if (balanceFactor(node->right) > 0)
        {
            node->right = rotateRight(node->right); // RL
        }
        node = rotateLeft(node);
    }
    return node;
}
static Node *insertNode(Node *node, int id, int s, int e)
{
    if (!node)
    {
        return new Node(id, s, e);
    }
    if (less_key(s, id, node->s, node->id))
    {
        node->left = insertNode(node->left, id, s, e);
    }
    else
    {
        node->right = insertNode(node->right, id, s, e);
    }
    return fix(node);
}

static Node *eraseNode(Node *node, int s, int id)
{
    if (!node)
    {
        return nullptr;
    }
    if (less_key(s, id, node->s, node->id))
    {
        node->left = eraseNode(node->left, s, id);
    }
    else if (less_key(node->s, node->id, s, id))
    {
        node->right = eraseNode(node->right, s, id);
    }
    else
    {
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
            Node *succ = node->right;//2 children exits
            while (succ->left){
                succ = succ->left;
            }
            node->id = succ->id;
            node->s = succ->s;
            node->e = succ->e;
            node->right = eraseNode(node->right, succ->s, succ->id);
        }
    }
    return fix(node);
}
static inline bool overlaps(int aS, int aE, int bS, int bE)
{
    return aS < bE && bS < aE;
}

static bool searchAnyConflict(Node *node, int qs, int qe)
{
    Node *x = node;
    while (x)
    {
        if (overlaps(x->s, x->e, qs, qe))
            return true;
        if (x->left && maxEndOf(x->left) > qs)
            x = x->left;
        else
            x = x->right;
    }
    return false;
}
static void collectOverlaps(Node *node, int qs, int qe, vector<int> &out)
{
    if (!node)
        return;
    if (node->left && maxEndOf(node->left) > qs)
        collectOverlaps(node->left, qs, qe, out);
    if (overlaps(node->s, node->e, qs, qe))
        out.push_back(node->id);
    if (node->s < qe && node->right)
        collectOverlaps(node->right, qs, qe, out);
}
static void collectAt(Node *node, int t, vector<int> &out)
{
    if (!node)
        return;
    if (node->left && maxEndOf(node->left) > t)
        collectAt(node->left, t, out);
    if (node->s <= t && t < node->e)
        out.push_back(node->id);
    if (node->s <= t && node->right)
        collectAt(node->right, t, out);
}
static Node *findNext(Node *root, int t)
{
    Node *result = nullptr;
    Node *cur = root;
    while (cur)
    {
        if (cur->s >= t)
        {
            result = cur;
            cur = cur->left;
        }
        else
            cur = cur->right;
    }
    return result;
}
static string printTree(Node *node)
{
    if (!node)
        return "";
    if (!node->left && !node->right)
        return to_string(node->id);
    return to_string(node->id) + "(" + printTree(node->left) + "," + printTree(node->right) + ")";
}

static void destroyTree(Node *node)
{
    if (!node)
        return;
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
    int nextId = 1;
    unordered_map<int, pair<int, int>> idToInterval;

    Stat sAdd, sRemove, sUpdate, sConflict, sOverlaps, sAt, sNext;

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

        if (cmd == "ADD")
        {
            int s, e;
            iss >> s >> e;
            int id = nextId++;
            auto t0 = Clock::now();
            root = insertNode(root, id, s, e);
            auto t1 = Clock::now();
            sAdd.add(chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());

            idToInterval[id] = {s, e};
            out << printTree(root) << "\n";
        }
        else if (cmd == "REMOVE")
        {
            int id;
            iss >> id;
            auto it = idToInterval.find(id);
            if (it == idToInterval.end())
            {
                out << "not found\n";
            }
            else
            {
                int s = it->second.first;
                auto t0 = Clock::now();
                root = eraseNode(root, s, id);
                auto t1 = Clock::now();
                sRemove.add(chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
                idToInterval.erase(it);
                out << printTree(root) << "\n";
            }
        }
        else if (cmd == "UPDATE")
        {
            int id, s, e;
            iss >> id >> s >> e;
            auto it = idToInterval.find(id);
            if (it == idToInterval.end())
            {
                out << "not found\n";
            }
            else
            {
                int oldS = it->second.first;
                auto t0 = Clock::now();
                root = eraseNode(root, oldS, id);
                root = insertNode(root, id, s, e);
                auto t1 = Clock::now();
                sUpdate.add(chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
                it->second = {s, e};
                out << printTree(root) << "\n";
            }
        }
        else if (cmd == "CONFLICT")
        {
            int s, e;
            iss >> s >> e;
            auto t0 = Clock::now();
            bool has = searchAnyConflict(root, s, e);
            auto t1 = Clock::now();
            sConflict.add(chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());

            out << (has ? "yes" : "no") << "\n";
        }
        else if (cmd == "OVERLAPS")
        {
            int s, e;
            iss >> s >> e;
            vector<int> ids;
            auto t0 = Clock::now();
            collectOverlaps(root, s, e, ids);
            auto t1 = Clock::now();
            sOverlaps.add(chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());

            if (ids.empty())
                out << "none\n";
            else
            {
                for (size_t i = 0; i < ids.size(); ++i)
                {
                    if (i)
                        out << " ";
                    out << ids[i];
                }
                out << "\n";
            }
        }
        else if (cmd == "AT")
        {
            int t;
            iss >> t;
            vector<int> ids;
            auto t0 = Clock::now();
            collectAt(root, t, ids);
            auto t1 = Clock::now();
            sAt.add(chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());

            if (ids.empty())
                out << "none\n";
            else
            {
                for (size_t i = 0; i < ids.size(); ++i)
                {
                    if (i)
                        out << " ";
                    out << ids[i];
                }
                out << "\n";
            }
        }
        else if (cmd == "NEXT")
        {
            int t;
            iss >> t;
            auto t0 = Clock::now();
            Node *res = findNext(root, t);
            auto t1 = Clock::now();
            sNext.add(chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());

            if (!res)
                out << "none\n";
            else
                out << res->id << " " << res->s << " " << res->e << "\n";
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
    printStat("add", sAdd);
    printStat("remove", sRemove);
    printStat("update", sUpdate);
    printStat("conflict", sConflict);
    printStat("overlaps", sOverlaps);
    printStat("at", sAt);
    printStat("next", sNext);

    return 0;
}