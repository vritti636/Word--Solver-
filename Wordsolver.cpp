// wordsolver_mingw_safe.cpp
// Compile (MinGW): g++ -std=c++17 -O2 wordsolver_mingw_safe.cpp -o wordsolver_mingw_safe
// Run: ./wordsolver_mingw_safe

#include <bits/stdc++.h>
using namespace std;

/* ------------------ Simple vector-based Trie ------------------ */
struct Trie {
    struct Node {
        array<int,26> nxt;
        bool terminal;
        Node() { nxt.fill(-1); terminal = false; }
    };
    vector<Node> nodes;
    Trie(){ nodes.emplace_back(); } // root = 0

    static string normalize(const string &s){
        string out;
        for(char ch : s) if(isalpha((unsigned char)ch)) out.push_back((char)tolower(ch));
        return out;
    }

    void insert(const string &raw){
        string s = normalize(raw);
        if(s.empty()) return;
        int cur = 0;
        for(char ch : s){
            int i = ch - 'a';
            if(nodes[cur].nxt[i] == -1){
                nodes[cur].nxt[i] = (int)nodes.size();
                nodes.emplace_back();
            }
            cur = nodes[cur].nxt[i];
        }
        nodes[cur].terminal = true;
    }

    bool contains(const string &raw) const {
        string s = normalize(raw);
        int cur = 0;
        for(char ch : s){
            int i = ch - 'a';
            if(i < 0 || i > 25) return false;
            cur = nodes[cur].nxt[i];
            if(cur == -1) return false;
        }
        return nodes[cur].terminal;
    }

    void collect_wildcard(const string &raw_pattern, vector<string> &out) const {
        string pat = normalize(raw_pattern);
        string cur;
        function<void(int,int)> dfs = [&](int node, int pos){
            if(node == -1) return;
            if(pos == (int)pat.size()){
                if(nodes[node].terminal) out.push_back(cur);
                return;
            }
            char c = pat[pos];
            if(c == '?'){
                for(int j=0;j<26;j++){
                    int nxt = nodes[node].nxt[j];
                    if(nxt != -1){
                        cur.push_back(char('a'+j));
                        dfs(nxt, pos+1);
                        cur.pop_back();
                    }
                }
            } else {
                int j = c - 'a';
                if(j < 0 || j > 25) return;
                int nxt = nodes[node].nxt[j];
                if(nxt != -1){
                    cur.push_back(c);
                    dfs(nxt, pos+1);
                    cur.pop_back();
                }
            }
        };
        dfs(0,0);
    }
};

/* ------------------ Different dictionary generator ------------------ */
vector<string> generate_dictionary(size_t target = 6000){
    vector<string> seed = {
        "about","above","actor","add","after","again","age","agree","air","all",
        "also","always","and","animal","answer","appear","apple","apply","area","arm",
        "army","around","art","article","artist","ask","attack","attention","audio","author",
        "available","avoid","baby","back","bad","bag","ball","bank","bar","base","be",
        "beat","beautiful","because","become","bed","before","begin","behavior","behind","believe",
        "best","better","between","beyond","big","bill","bird","black","blue","board",
        "body","book","born","both","box","boy","break","bring","brother","build",
        "business","call","camera","capital","car","card","care","case","catch","cause",
        "center","chair","change","charge","check","child","choice","choose","church","city",
        "class","clear","climb","clock","close","coach","cold","collection","college","color",
        "come","common","company","compare","computer","concern","cost","country","couple","course",
        "court","cover","create","credit","crime","culture","cup","current","customer","cut",
        "data","dark","date","day","dead","deal","death","debate","decide","deep",
        "degree","deliver","demand","department","design","develop","development","die","difference","different",
        "difficult","direction","director","discover","discussion","disease","do","doctor","dog","door",
        "down","draw","dream","drive","drop","during","each","early","east","easy",
        "eat","economic","education","effect","effort","eight","either","election","else","employee",
        "energy","enjoy","enough","enter","environment","especially","establish","even","event","ever",
        "every","example","experience","expert","explain","eye","face","fact","factor","fail",
        "family","far","fast","father","fear","feel","few","field","fight","figure",
        "film","final","find","fine","finger","finish","fire","firm","first","fish",
        "floor","fly","focus","follow","food","foot","force","foreign","forget","form",
        "former","forward","four","free","friend","from","front","full","fund","future",
        "game","garden","gas","general","generation","get","girl","give","glass","go",
        "goal","good","government","great","green","ground","group","grow","guess","guest"
    };

    vector<string> tech = {"api","app","dev","data","db","ux","ui","ai","ml","net","web","bot","svc","pkg"};
    vector<string> prefixes = {"micro","nano","multi","hyper","neo","meta","eco","bio","tele","auto"};
    vector<string> suffixes = {"ing","ed","er","ly","ness","ment","able","less","ify","ize"};

    mt19937 rng(123456); // deterministic for reproducibility
    unordered_set<string> pool;
    pool.reserve(target * 2);

    for(const auto &w: seed) pool.insert(w);
    for(const auto &w: tech) pool.insert(w);

    // compound seed+seed
    for(size_t i=0;i<seed.size() && pool.size() < target*2; ++i){
        for(size_t j=0;j<seed.size() && pool.size() < target*2; ++j){
            string s = seed[i] + seed[j];
            if(s.size() <= 24) pool.insert(s);
        }
    }
    for(const auto &pre: prefixes) for(const auto &w: seed) if(pool.size() < target*2) pool.insert(pre + w);
    for(const auto &w: seed) for(const auto &suf: suffixes) if(pool.size() < target*2) pool.insert(w + suf);

    for(size_t i=0;i<seed.size() && pool.size() < target*2; ++i){
        string s = seed[i] + tech[i % tech.size()];
        pool.insert(s);
    }

    vector<string> v; v.reserve(pool.size());
    for(const auto &w: pool) v.push_back(w);
    shuffle(v.begin(), v.end(), rng);

    if(v.size() > target) v.resize(target);
    while(v.size() < target) v.push_back(seed[v.size() % seed.size()]);
    shuffle(v.begin(), v.end(), rng);
    return v;
}

/* ------------------ Boggle solver ------------------ */
const int KDR[8] = {-1,-1,-1,0,0,1,1,1};
const int KDC[8] = {-1,0,1,-1,1,-1,0,1};

vector<string> solve_boggle_grid(const Trie &trie, vector<string> board, int min_word_len=3){
    int R = (int)board.size();
    if(R==0) return {};
    int C = (int)board[0].size();
    for(auto &row : board) for(char &ch : row) ch = (char)tolower((unsigned char)ch);
    set<string> outset;
    vector<vector<char>> used(R, vector<char>(C,0));
    string cur;
    function<void(int,int,int)> dfs = [&](int node_idx, int r, int c){
        if(r<0||r>=R||c<0||c>=C) return;
        if(used[r][c]) return;
        char ch = board[r][c];
        if(ch < 'a' || ch > 'z') return;
        int ci = ch - 'a';
        int next_idx = trie.nodes[node_idx].nxt[ci];
        if(next_idx == -1) return;
        used[r][c] = 1;
        cur.push_back(ch);
        if(trie.nodes[next_idx].terminal && (int)cur.size() >= min_word_len) outset.insert(cur);
        for(int k=0;k<8;k++) dfs(next_idx, r+KDR[k], c+KDC[k]);
        cur.pop_back(); used[r][c] = 0;
    };

    for(int r=0;r<R;r++) for(int c=0;c<C;c++) dfs(0,r,c);
    vector<string> results(outset.begin(), outset.end());
    sort(results.begin(), results.end(), [](const string &a,const string &b){
        if(a.size() != b.size()) return a.size() > b.size();
        return a < b;
    });
    return results;
}

/* ------------------ Word ladder ------------------ */
int word_ladder_length(const string &start_raw, const string &target_raw, const unordered_set<string> &dict){
    string start = Trie::normalize(start_raw);
    string target = Trie::normalize(target_raw);
    if(start.empty() || target.empty() || start.size() != target.size()) return 0;
    if(start == target) return 1;

    queue<pair<string,int>> q;

    // MinGW-safe: use emplace to avoid brace-init conversion issues
    q.emplace(start, 1);

    unordered_set<string> seen;
    seen.insert(start);

    while(!q.empty()){
        pair<string,int> pr = q.front(); q.pop();
        string w = pr.first;
        int dist = pr.second;
        string temp = w;
        for(size_t i=0;i<temp.size(); ++i){
            char orig = temp[i];
            for(char c='a'; c<='z'; ++c){
                if(c == orig) continue;
                temp[i] = c;
                if(temp == target) return dist + 1;
                if(dict.count(temp) && !seen.count(temp)){
                    seen.insert(temp);
                    // MinGW-safe emplace
                    q.emplace(temp, dist+1);
                }
            }
            temp[i] = orig;
        }
    }
    return 0;
}

/* ------------------ Anagrams/subset finder ------------------ */
vector<string> find_words_from_letters(const Trie &trie, const string &letters){
    array<int,26> freq; freq.fill(0);
    for(char ch : letters) if(isalpha((unsigned char)ch)) freq[tolower(ch)-'a']++;
    vector<string> out;
    string cur;
    function<void(int)> dfs = [&](int node_idx){
        if(node_idx == -1) return;
        if(trie.nodes[node_idx].terminal && !cur.empty()) out.push_back(cur);
        for(int j=0;j<26;j++){
            if(freq[j] > 0){
                int nxt = trie.nodes[node_idx].nxt[j];
                if(nxt != -1){
                    freq[j]--; cur.push_back('a'+j);
                    dfs(nxt);
                    cur.pop_back(); freq[j]++;
                }
            }
        }
    };
    dfs(0);
    sort(out.begin(), out.end(), [](const string &a,const string &b){
        if(a.size() != b.size()) return a.size() > b.size();
        return a < b;
    });
    out.erase(unique(out.begin(), out.end()), out.end());
    return out;
}

/* ------------------ Scramble puzzle ------------------ */
string scramble(const string &w, mt19937 &rng){
    string s = w;
    if(s.size() <= 1) return s;
    for(int tries=0; tries<20; ++tries){
        shuffle(s.begin(), s.end(), rng);
        if(s != w) return s;
    }
    rotate(s.begin(), s.begin()+1, s.end());
    return s;
}

/* ------------------ UI ------------------ */
void show_menu(){
    cout << "\n=== WordTool (MinGW-safe) ===\n";
    cout << "1) Regenerate dictionary\n";
    cout << "2) Word lookup\n";
    cout << "3) Words from letters\n";
    cout << "4) Pattern search (? wildcard)\n";
    cout << "5) Boggle solver\n";
    cout << "6) Word ladder\n";
    cout << "7) Scramble puzzle\n";
    cout << "8) Show sample words\n";
    cout << "9) Quit\n";
    cout << "Choice: " << flush;
}

int main(){
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    cout << "Building initial dictionary...\n";
    vector<string> dict = generate_dictionary(6000);
    cout << "Dictionary size: " << dict.size() << "\n";

    Trie trie;
    unordered_set<string> dictset;
    dictset.reserve(dict.size()*2);
    for(auto &w: dict){ trie.insert(w); dictset.insert(Trie::normalize(w)); }

    mt19937 rng((unsigned)chrono::high_resolution_clock::now().time_since_epoch().count());
    uniform_int_distribution<int> picker(0, (int)dict.size()-1);

    while(true){
        show_menu();
        int ch;
        if(!(cin >> ch)){
            cout << "Enter a number 1..9\n";
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            continue;
        }
        if(ch == 1){
            cout << "Regenerating dictionary...\n";
            dict = generate_dictionary(6000);
            trie = Trie(); dictset.clear();
            for(auto &w: dict){ trie.insert(w); dictset.insert(Trie::normalize(w)); }
            cout << "Done. size: " << dict.size() << "\n";
        }
        else if(ch == 2){
            cout << "Word? " << flush;
            string w; cin >> w;
            cout << (trie.contains(w) ? "FOUND\n" : "NOT FOUND\n");
        }
        else if(ch == 3){
            cout << "Letters: " << flush;
            string letters; cin >> letters;
            auto out = find_words_from_letters(trie, letters);
            cout << "Found " << out.size() << " words:\n";
            for(auto &s: out) cout << s << "\n";
        }
        else if(ch == 4){
            cout << "Pattern (? wildcard): " << flush;
            string pat; cin >> pat;
            vector<string> matches;
            trie.collect_wildcard(pat, matches);
            sort(matches.begin(), matches.end(), [](const string &a,const string &b){ if(a.size()!=b.size()) return a.size()>b.size(); return a<b; });
            cout << "Matches: " << matches.size() << "\n";
            for(auto &s: matches) cout << s << "\n";
        }
        else if(ch == 5){
            int R,C; cout << "Rows Cols: " << flush;
            cin >> R >> C;
            if(R <=0 || C <=0){ cout << "Bad size\n"; continue; }
            vector<string> board(R);
            cout << "Enter rows (letters no spaces):\n";
            for(int i=0;i<R;i++) cin >> board[i];
            int minlen = 3;
            cout << "Min length (default 3): " << flush;
            string line; getline(cin, line); // consume newline
            if(!getline(cin, line)) line = "";
            if(!line.empty()){
                try { minlen = stoi(line); } catch(...) { minlen = 3; }
            }
            auto found = solve_boggle_grid(trie, board, minlen);
            cout << "Found " << found.size() << " words:\n";
            for(auto &s: found) cout << s << "\n";
        }
        else if(ch == 6){
            cout << "Start Target: " << flush;
            string a,b; cin >> a >> b;
            if(a.size() != b.size()){ cout << "Same length required\n"; continue; }
            int len = word_ladder_length(a,b,dictset);
            if(len == 0) cout << "No ladder or missing words\n";
            else cout << "Length (including start): " << len << "\n";
        }
        else if(ch == 7){
            string pickw;
            for(int tries=0; tries<200; ++tries){
                string cand = dict[picker(rng)];
                if(cand.size() >= 4){ pickw = cand; break; }
            }
            if(pickw.empty()){ cout << "No suitable puzzle word\n"; continue; }
            string scr = scramble(pickw, rng);
            cout << "\nScrambled: " << scr << "\nLength: " << pickw.size() << "\n";
            cout << "Type 'reveal' to show answer, ENTER to return: " << flush;
            string junk;
            getline(cin, junk); // consume newline
            string cmd; getline(cin, cmd);
            if(cmd == "reveal") cout << "Answer: " << pickw << "\n";
            else cout << "Returning\n";
        }
        else if(ch == 8){
            cout << "Sample words:\n";
            for(int i=0;i<20 && i<(int)dict.size(); ++i) cout << dict[i] << "\n";
        }
        else if(ch == 9){
            cout << "Goodbye\n"; break;
        }
        else {
            cout << "Choose 1..9\n";
        }
    }
    return 0;
}



