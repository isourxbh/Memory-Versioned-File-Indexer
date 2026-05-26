#include <iostream>
#include <vector>
#include <algorithm>
#include <chrono>
#include <fstream>
#include <string>
#include <unordered_map>
using namespace std;

static string Lowercase(string str) {
  for (char &c : str)
    c = tolower(static_cast<unsigned char>(c));
  return str;
}

template <typename V> class KeyValueStore {
  unordered_map<string, V> data;

public:
  void set(const string &key, const V &val) { data[key] = val; }
  V get(const string &key) const {
    auto it = data.find(key);
    return it != data.end() ? it->second : V{};
  }
  bool has(const string &key) const { return data.count(key); }
  void increment(const string &key) { data[key]++; }
  void increment(const string &key, int n) { data[key] += n; } 
  const unordered_map<string, V> &all() const { return data; }
};

class BufferedFileReader {
  ifstream fin;
  char *buf;
  size_t bufBytes; 
  size_t lastRead; 
  bool finished;

public:
  BufferedFileReader(const string &path, size_t bufKB) {
    if (bufKB < 256 || bufKB > 1024)
      throw invalid_argument("Buffer size must be 256–1024 KB.");
      
    // FIX: Open file and verify BEFORE allocating memory to prevent leaks
    fin.open(path, ios::binary);
    if (!fin.is_open())
      throw runtime_error("Cannot open file: " + path);
      
    bufBytes = bufKB * 1024;
    buf = new char[bufBytes];
    finished = false;
    lastRead = 0;
  }
  ~BufferedFileReader() { delete[] buf; }

  BufferedFileReader(const BufferedFileReader &) = delete;
  BufferedFileReader &operator=(const BufferedFileReader &) = delete;

  bool done() const { return finished; }
  const char *data() const { return buf; }
  size_t bytesRead() const { return lastRead; }
  size_t capacityKB() const { return bufBytes / 1024; }

  size_t nextChunk() {
    if (finished)
      return 0;
    fin.read(buf, bufBytes);
    lastRead = fin.gcount();
    if (lastRead == 0)
      finished = true;
    return lastRead;
  }
};

class Tokenizer {
public:
  virtual ~Tokenizer() = default;
  
  virtual void extract(const char *data, size_t length, string &carry,
                       vector<string> &out) = 0;
};

class LineTokenizer : public Tokenizer {
public:
  void extract(const char *data, size_t length, string &carry,
               vector<string> &out) override {
    for (size_t i = 0; i < length; ++i) {
      if (data[i] == '\n') {
        if (!carry.empty()) {
          out.push_back(carry);
          carry.clear();
        }
      } else {
        carry += data[i];
      }
    }
  }
};

class AlphanumTokenizer : public Tokenizer {
public:
  void extract(const char *data, size_t length, string &carry,
               vector<string> &out) override {
    for (size_t i = 0; i < length; ++i) {
      unsigned char c = data[i];
      if (isalnum(c)) {
        carry += static_cast<char>(tolower(c));
      } else if (!carry.empty()) {
        out.push_back(carry);
        carry.clear();
      }
    }
  }
};

// Moved VersionedIndex ABOVE QueryProcessor
class VersionedIndex {
  unordered_map<string, KeyValueStore<int>> store; 
public:
  
  void build(const string &version, const string &filePath, size_t buffKB) {
    if (store.count(version))
      throw runtime_error("Version '" + version + "' already indexed.");

    BufferedFileReader reader(filePath, buffKB);
    AlphanumTokenizer tok;  
    Tokenizer *base = &tok; 
    KeyValueStore<int> freq;
    string carry;
    vector<string> words;

    while (!reader.done()) {
      size_t n = reader.nextChunk();
      if (n == 0)
        break;
      words.clear();
      base->extract(reader.data(), n, carry, words);
      for (const string &w : words)
        freq.increment(w);
    }
 
    if (!carry.empty()) {
      freq.increment(carry);
      carry.clear();
    }

    store[version] = freq;
  }

  int wordFreq(const string &version, const string &word) const {
    auto it = store.find(version);
    if (it == store.end())
      throw runtime_error("Version '" + version + "' not found.");
    return it->second.get(Lowercase(word));
  }

  const KeyValueStore<int> &getMap(const string &version) const {
    auto it = store.find(version);
    if (it == store.end())
      throw runtime_error("Version '" + version + "' not found.");
    return it->second;
  }
};

// QueryProcessor can now safely use VersionedIndex methods
class QueryProcessor {
  VersionedIndex& idx;

public:
  explicit QueryProcessor(VersionedIndex &vi) : idx(vi) {}

  void diffQuery(const string &v1, const string &v2, const string &word) const {
    int c1 = idx.wordFreq(v1, word);
    int c2 = idx.wordFreq(v2, word);
    cout << "Word     : " << Lowercase(word) << "\n"
         << "Count in " << v1 << " : " << c1 << "\n"
         << "Count in " << v2 << " : " << c2 << "\n"
         << "Diff (" << v1 << " - " << v2 << ") : " << c1 - c2 << "\n";
  }

  void wordQuery(const string &ver, const string &word) const {
    int cnt = idx.wordFreq(ver, word);
    cout << "Word     : " << Lowercase(word) << "\n"
         << "Count    : " << cnt << "\n";
  }

  void topQuery(const string &ver, int m) const {
    const auto &mp = idx.getMap(ver).all();
    vector<pair<string, int>> items(mp.begin(), mp.end());

    sort(items.begin(), items.end(),
         [](const pair<string, int> &a, const pair<string, int> &b) {
           return a.second != b.second ? a.second > b.second
                                       : a.first < b.first;
         });

    if (m > (int)items.size())
      m = (int)items.size();
    cout << "Top " << m << " words:\n";
    for (int i = 0; i < m; ++i)
      cout << "  " << i + 1 << ". " << items[i].first << " — "
           << items[i].second << "\n";
  }
};

static string flag(int argc, char *argv[], const string &name) {
  for (int i = 1; i + 1 < argc; ++i)
    if (string(argv[i]) == name)
      return argv[i + 1];
  return "";
}

int main(int argc, char *argv[]) {
  try {
    auto t0 = chrono::steady_clock::now();

    string bufStr = flag(argc, argv, "--buffer");
    string query = flag(argc, argv, "--query");
    if (query.empty() || bufStr.empty())
      throw invalid_argument(
          "Required: --query <word|top|diff>  --buffer <256-1024>");

    size_t bufKB = stoul(bufStr);
    VersionedIndex vi;

    if (query == "word" || query == "top") {
      string ver = flag(argc, argv, "--version");
      string file = flag(argc, argv, "--file");
      
      if (file.empty() || ver.empty())
        throw invalid_argument("Need --file and --version.");

      vi.build(ver, file, bufKB);
      QueryProcessor qp(vi);

      cout << "Version  : " << ver << "\n"
           << "Buffer   : " << bufKB << " KB\n"
           << "Query    : " << query << "\n";

      if (query == "word") {
        string word = flag(argc, argv, "--word");
        if (word.empty())
          throw invalid_argument("Need --word.");
        qp.wordQuery(ver, word);
      }
      else {
        string ts = flag(argc, argv, "--top");
        if (ts.empty())
          throw invalid_argument("Need --top.");
        qp.topQuery(ver, stoi(ts));
      }

    }
    else if (query == "diff") {
      string f1 = flag(argc, argv, "--file1");
      string v1 = flag(argc, argv, "--version1");
      string f2 = flag(argc, argv, "--file2");
      string v2 = flag(argc, argv, "--version2");
      string wd = flag(argc, argv, "--word");
      if (wd.empty() || f1.empty() ||  f2.empty() || v1.empty() || v2.empty() )
        throw invalid_argument(
            "Need --file1,--version1,--file2,--version2,--word.");

      vi.build(v2, f2, bufKB);
      vi.build(v1, f1, bufKB);
      QueryProcessor qp(vi);

      cout << "Version1 : " << v1 << "\n"
           << "Version2 : " << v2 << "\n"
           << "Buffer   : " << bufKB << " KB\n"
           << "Query    : diff\n";
      qp.diffQuery(v1, v2, wd);

    } 
    else {
      throw invalid_argument("Unknown query: " + query);
    }

    auto t1 = chrono::steady_clock::now();
    double secs = chrono::duration<double>(t1 - t0).count();
    cout << "Time     : " << secs << " s\n";

  } 
  catch (const exception &e) {
    cerr << "Error: " << e.what() << "\n";
    return 1;
  }

  return 0;
}