#include <bits/stdc++.h>
using namespace std;

const int INITIAL_TABLE_SIZE = 13;
const double EXPAND_LOAD_FACTOR = 0.5;
const double SHRINK_LOAD_FACTOR = 0.25;
const int CUSTOM_C1 = 1;
const int CUSTOM_C2 = 1;
const int WORD_LENGTH = 10;
const int NUM_WORDS_TO_INSERT = 10000;
const int NUM_SEARCH_QUERIES = 1000;

bool isPrime(int n)
{
    if (n < 2)
        return false;
    for (int i = 2; i * i <= n; i++)
    {
        if (n % i == 0)
            return false;
    }
    return true;
}

int nextPrime(int n)
{
    int candidate = n + 1;
    while (!isPrime(candidate))
        candidate++;
    return candidate;
}

int prevPrime(int n)
{
    int candidate = n - 1;
    while (candidate > 1 && !isPrime(candidate))
        candidate--;
    return candidate;
}

static mt19937 rng((unsigned)chrono::steady_clock::now().time_since_epoch().count());

string generateRandomWord(int length)
{
    static uniform_int_distribution<int> dist(0, 25);
    string w;
    w.reserve(length);
    for (int i = 0; i < length; i++)
        w.push_back((char)('a' + dist(rng)));
    return w;
}
vector<string> generateUniqueWords(int count, int length)
{
    vector<string> words;
    words.reserve(count);
    
    while ((int)words.size() < count)
    {
        string w = generateRandomWord(length);
        bool duplicate = false;
        for (const string& existingWord : words)
        {
            if (existingWord == w)
            {
                duplicate = true;
                break;
            }
        }
        if (!duplicate)
        {
            words.push_back(w);
        }
    }
    
    return words;
}
// Hash1: djb2 string hashing
unsigned long hash1(const string &s)
{
    unsigned long h = 5381;
    for (char c : s)
    {
        h = h * 33 + c; // ((h << 5) + h) + c
    }
    return h;
}

// Hash2:polynomial rolling hash prime base 131
unsigned long hash2(const string &s)
{
    unsigned long h = 0;
    const unsigned long p = 131;
    for (char c : s)
    {
        h = h * p + c;
    }
    return h;
}

int auxHash(const string &s, int tableSize)
{
    unsigned long h = 0;
    for (char c : s)
    {
        h = h * 37 + c;
    }
    return 1 + (int)(h % (unsigned long)(tableSize - 1));
}

enum ResolutionMethod
{
    CHAINING,
    DOUBLE_HASHING,
    CUSTOM_PROBING
};

enum SlotStatus
{
    EMPTY,
    OCCUPIED,
    DELETED
};

class HashTable
{
private:
    ResolutionMethod method;
    int hashChoice;
    int tableSize;
    int numElements;
    vector<list<pair<string, int>>> chainTable;
    vector<SlotStatus> status;
    vector<pair<string, int>> slots;
  //vector<int> homeCount;
    long long totalCollisions;
    int insertionsSinceLastExpansion;
    int deletionsSinceLastCompaction;

    int homeIndex(const string &key, int size) const
    {
        unsigned long h;
        if (hashChoice == 1)
        {
            h = hash1(key);
        }
        else
        {
            h = hash2(key);
        }
        return (int)(h % (unsigned long)size);
    }

    void allocate(int size)
    {
        tableSize = size;
        if (method == CHAINING)
        {
            chainTable.assign(size, {});
        }
        else
        {
            status.assign(size, EMPTY);
            slots.assign(size, make_pair(string(), 0));
        }
    }
    void rehash(int newSize)
    {
        vector<pair<string, int>> elems;
        if (method == CHAINING)
        {
            for (auto &bucket : chainTable)
                for (auto &kv : bucket)
                    elems.push_back(kv);
        }
        else
        {
            for (int i = 0; i < tableSize; i++)
                if (status[i] == OCCUPIED)
                    elems.push_back(slots[i]);
        }
        allocate(newSize);
        numElements = 0;
        for (auto &kv : elems){
            rawInsert(kv.first, kv.second, false);   
        }
    }

    void maybeExpand()
    {
        double lf = (double)numElements / tableSize;
        if (lf > EXPAND_LOAD_FACTOR && insertionsSinceLastExpansion >= numElements / 2)
        {
            rehash(nextPrime(tableSize * 2));
            insertionsSinceLastExpansion = 0;
        }
    }

    void maybeShrink()
    {
        if (tableSize == INITIAL_TABLE_SIZE)
            return;
        double lf = (double)numElements / tableSize;
        if (lf < SHRINK_LOAD_FACTOR && deletionsSinceLastCompaction >= numElements / 2)
        {
            int newSize = prevPrime(tableSize / 2);
            if (newSize < INITIAL_TABLE_SIZE)
                newSize = INITIAL_TABLE_SIZE;
            rehash(newSize);
            deletionsSinceLastCompaction = 0;
        }
    }
    bool rawInsert(const string &key, int value, bool countStats)
    {
        if (rawSearch(key).found)
            return false;

        int home = homeIndex(key, tableSize);
        if (method == CHAINING)
        {
            if (countStats && !chainTable[home].empty()) {
                totalCollisions++;
            }

            
            chainTable[home].push_back({key, value});
        }
        else
        {
            int aux = auxHash(key, tableSize);
            int idx = home, i = 0;
            while (status[idx] == OCCUPIED)
            {
                if (countStats) {
                    totalCollisions++;
                }
                i++;
                if (method == DOUBLE_HASHING)
                    idx = (int)(((long long)home + (long long)i * aux) % tableSize);
                else
                    idx = (int)((((long long)home + (long long)CUSTOM_C1 * i * aux + (long long)CUSTOM_C2 * i * i) % tableSize + tableSize) % tableSize);
            }
            status[idx] = OCCUPIED;
            slots[idx] = {key, value};
        }

        numElements++;
        if (countStats)
        {
            insertionsSinceLastExpansion++;
            maybeExpand();
        }
        return true;
    }

    struct SearchResult
    {
        bool found;
        int value;
        int hits;
    };
    SearchResult rawSearch(const string &key) const
    {
        int home = homeIndex(key, tableSize);
        if (method == CHAINING)
        {
            int hits = 0;
            for (auto &kv : chainTable[home])
            {
                hits++;
                if (kv.first == key)
                    return {true, kv.second, hits};
            }
            return {false, 0, hits};
        }
        else
        {
            int aux = auxHash(key, tableSize);
            int idx = home, i = 0, hits = 0;
            while (status[idx] != EMPTY && i <= tableSize)
            {
                hits++;
                if (status[idx] == OCCUPIED && slots[idx].first == key)
                    return {true, slots[idx].second, hits};
                i++;              
                if (method == DOUBLE_HASHING)
                    idx = (int)(((long long)home + (long long)i * aux) % tableSize);
                else
                    idx = (int)((((long long)home + (long long)CUSTOM_C1 * i * aux + (long long)CUSTOM_C2 * i * i) % tableSize + tableSize) % tableSize);
            }
            return {false, 0, hits};
        }
    }

public:
    HashTable(ResolutionMethod m, int hChoice)
        : method(m), hashChoice(hChoice), numElements(0),
          totalCollisions(0), insertionsSinceLastExpansion(0),
          deletionsSinceLastCompaction(0)
    {
        allocate(INITIAL_TABLE_SIZE);
    }

    bool insert(const string &key, int value) { return rawInsert(key, value, true); }
    int search(const string &key, int &value) const
    {
        SearchResult r = rawSearch(key);
        if (r.found)
        {
            value = r.value;
            return r.hits;
        }
        return -1;
    }

    bool remove(const string &key)
    {
        if (method == CHAINING)
        {
            int home = homeIndex(key, tableSize);
            auto &bucket = chainTable[home];
            for (auto it = bucket.begin(); it != bucket.end(); ++it)
            {
                if (it->first == key)
                {
                    bucket.erase(it);
                    numElements--;
                    deletionsSinceLastCompaction++;
                    maybeShrink();
                    return true;
                }
            }
            return false;
        }
        else
        {
            int home = homeIndex(key, tableSize);
            int aux = auxHash(key, tableSize);
            int idx = home, i = 0;
            while (status[idx] != EMPTY && i <= tableSize)
            {
                if (status[idx] == OCCUPIED && slots[idx].first == key)
                {
                    status[idx] = DELETED;
                    numElements--;
                    deletionsSinceLastCompaction++;
                    maybeShrink();
                    return true;
                }
                i++;
                if (method == DOUBLE_HASHING)
                    idx = (int)(((long long)home + (long long)i * aux) % tableSize);
                else
                    idx = (int)((((long long)home + (long long)CUSTOM_C1 * i * aux + (long long)CUSTOM_C2 * i * i) % tableSize + tableSize) % tableSize);
            }
            return false;
        }
    }

    long long getCollisions() const { return totalCollisions; }
    int getSize() const { return numElements; }
    int getCapacity() const { return tableSize; }
};

int main()
{
    cout << "Generating " << NUM_WORDS_TO_INSERT << " unique words of length "<< WORD_LENGTH << " ...\n";
    vector<string> words = generateUniqueWords(NUM_WORDS_TO_INSERT, WORD_LENGTH);
    vector<int> allIdx(words.size());
    iota(allIdx.begin(), allIdx.end(), 0);
    shuffle(allIdx.begin(), allIdx.end(), rng);
    vector<string> searchWords;
    for (int i = 0; i < NUM_SEARCH_QUERIES; i++)
        searchWords.push_back(words[allIdx[i]]);

    struct Result
    {
        long long collisions;
        double avgHits;
    };
    Result results[3][2];

    const char *methodNames[3] = {"Chaining Method", "Double Hashing", "Custom Probing"};
    ResolutionMethod methods[3] = {CHAINING, DOUBLE_HASHING, CUSTOM_PROBING};

    for (int m = 0; m < 3; m++)
    {
        for (int hc = 1; hc <= 2; hc++)
        {
            HashTable table(methods[m], hc);

            for (int i = 0; i < (int)words.size(); i++)
                table.insert(words[i], i + 1);

            long long totalHits = 0;
            for (auto &w : searchWords)
            {
                int value;
                int hits = table.search(w, value);
                totalHits += hits; // should always be found (never deleted here)
            }

            results[m][hc - 1].collisions = table.getCollisions();
            results[m][hc - 1].avgHits = (double)totalHits / searchWords.size();

            cout << "  [done] " << methodNames[m] << " / Hash" << hc << "  (final table size = " << table.getCapacity() << ")\n";
        }
    }
    
    cout << "\n================= REPORT =================\n";
    cout << left << setw(20) << "Method"
         << right << setw(15) << "Hash1-Coll" << setw(15) << "Hash1-AvgHits"
         << setw(15) << "Hash2-Coll" << setw(15) << "Hash2-AvgHits" << "\n";
    for (int m = 0; m < 3; m++)
    {
        cout << left << setw(20) << methodNames[m]
             << right << setw(15) << results[m][0].collisions
             << setw(15) << fixed << setprecision(3) << results[m][0].avgHits
             << setw(15) << results[m][1].collisions
             << setw(15) << fixed << setprecision(3) << results[m][1].avgHits
             << "\n";
    }
    return 0;
}