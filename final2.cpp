#include <iostream>
#include <vector>
#include <string>
#include <set>
#include <map>
#include <random>
#include <chrono>
#include <unordered_set>
#include <algorithm>
#include <climits>
#include <utility>
#include <unordered_map>

using namespace std;

// directions: up, right, down, left
int dx[4] = {-1,0,1,0};
int dy[4] = {0,1,0,-1};

// pair hash for unordered_set/map
struct PairHash {
    size_t operator()(const pair<int, int>& p) const noexcept {
        return (hash<int>()(p.first) ^ (hash<int>()(p.second) << 1));
    }
};

// Generate coordinates from moves
vector<pair<int,int>> generate_coords_from_moves(const vector<char>& moves) {
    vector<pair<int,int>> coords;
    coords.reserve(moves.size()+1);
    pair<int,int> cur = {0,0};
    coords.push_back(cur);
    int orient = 0; // initially "up"
    for (char m : moves) {
        if (m == 'L') orient = (orient + 3) % 4;
        else if (m == 'R') orient = (orient + 1) % 4;
        cur.first += dx[orient];
        cur.second += dy[orient];
        coords.push_back(cur);
    }
    return coords;
}

// Check for self-avoiding walk
bool is_self_avoiding(const vector<pair<int,int>>& coords) {
    unordered_set<pair<int,int>, PairHash> s;
    s.reserve(coords.size()*2);
    for (auto &p : coords) {
        if (s.find(p) != s.end()) return false;
        s.insert(p);
    }
    return true;
}

// Count H-H contacts
int count_HH_contacts(const string& seq, const vector<pair<int,int>>& coords) {
    int n = seq.size();
    if ((int)coords.size() != n) return INT_MIN/4;
    int contacts = 0;
    for (int i = 0; i < n; ++i) {
        if (seq[i] != 'H') continue;
        for (int j = i + 2; j < n; ++j) {
            if (seq[j] != 'H') continue;
            int man = abs(coords[i].first - coords[j].first) + abs(coords[i].second - coords[j].second);
            if (man == 1) contacts++;
        }
    }
    return contacts;
}

// Random valid self-avoiding moves
bool random_valid_moves(int n, vector<char>& out_moves, int attempts=1000) {
    if (n <= 1) { out_moves.clear(); return true; }
    random_device rd;
    mt19937 gen(rd());
    uniform_int_distribution<> moveDist(0,2);
    vector<char> cand(n-1);
    for (int t = 0; t < attempts; ++t) {
        for (int i = 0; i < n-1; ++i) {
            int v = moveDist(gen);
            cand[i] = (v==0?'F':(v==1?'L':'R'));
        }
        auto coords = generate_coords_from_moves(cand);
        if (is_self_avoiding(coords)) {
            out_moves = cand;
            return true;
        }
    }
    return false;
}

// Steepest-ascent hill climbing
vector<char> steepest_from_init(const string& seq, vector<char> moves) {
    int n = seq.size();
    auto coords = generate_coords_from_moves(moves);
    if (!is_self_avoiding(coords)) return moves; 
    int curScore = count_HH_contacts(seq, coords);

    while (true) {
        int bestInc = 0;
        int bestPos = -1;
        char bestMove = 'F';
        for (int idx = 0; idx < n-1; ++idx) {
            char orig = moves[idx];
            for (char cand : {'F','L','R'}) {
                if (cand == orig) continue;
                vector<char> nmoves = moves;
                nmoves[idx] = cand;
                auto ncoords = generate_coords_from_moves(nmoves);
                if (!is_self_avoiding(ncoords)) continue;
                int nscore = count_HH_contacts(seq, ncoords);
                int inc = nscore - curScore;
                if (inc > bestInc) { bestInc = inc; bestPos = idx; bestMove = cand; }
            }
        }
        if (bestInc > 0 && bestPos != -1) {
            moves[bestPos] = bestMove;
            coords = generate_coords_from_moves(moves);
            curScore += bestInc;
        } else break;
    }
    return moves;
}

// Hill climbing with random restarts
vector<char> hill_climb_with_restarts(const string& seq, int restarts=20) {
    int n = seq.size();
    vector<pair<int, vector<char>>> results;

    vector<vector<char>> initials;
    initials.push_back(vector<char>(max(0,n-1),'F'));

    vector<char> zig(max(0,n-1),'F');
    for (int i=0;i<n-1;i++) zig[i] = (i%2==0?'R':'L');
    initials.push_back(zig);

    initials.push_back(vector<char>(max(0,n-1),'R'));

    for (int k=0;k<restarts && k<50;k++) {
        vector<char> r;
        if (random_valid_moves(n, r, 2000)) initials.push_back(r);
    }

    sort(initials.begin(), initials.end());
    initials.erase(unique(initials.begin(), initials.end()), initials.end());

    for (auto &init : initials) {
        auto final_moves = steepest_from_init(seq, init);
        auto final_coords = generate_coords_from_moves(final_moves);
        if (!is_self_avoiding(final_coords)) continue;
        int final_score = count_HH_contacts(seq, final_coords);
        results.push_back({final_score, final_moves});
    }

    if (results.empty()) return vector<char>(max(0,n-1),'F');
    sort(results.begin(), results.end(), [](auto &a, auto &b){ return a.first > b.first; });
    return results[0].second;
}

void print_folding(const string& seq, const vector<char>& moves) {
    int n = seq.size();
    cout << "Sequence: " << seq << "\n";

    cout << "Moves   : ";
    for (char c : moves) cout << c;
    cout << "\n";

    auto coords = generate_coords_from_moves(moves);
    if (!is_self_avoiding(coords)) { 
        cout << "Invalid (self-collision)\n"; 
        return; 
    }
    int score = count_HH_contacts(seq, coords);
    cout << "H-H contacts: " << score << "\n";

    unordered_map<pair<int,int>, char, PairHash> grid;
    int minx = INT_MAX, maxx = INT_MIN, miny = INT_MAX, maxy = INT_MIN;
    for (int i = 0; i < n; ++i) {
        auto p = coords[i];
        grid[p] = seq[i];
        minx = min(minx, p.first);
        maxx = max(maxx, p.first);
        miny = min(miny, p.second);
        maxy = max(maxy, p.second);
    }

    cout << "Grid:\n";
    pair<int,int> start = coords[0];
    for (int x = minx-1; x <= maxx+1; ++x) {
        for (int y = miny-1; y <= maxy+1; ++y) {
            pair<int,int> p{x,y};
            if (p == start) cout << 'S';
            else if (grid.find(p) != grid.end()) cout << grid[p];
            else cout << '.';
        }
        cout << "\n";
    }
}


int main() {
    // generate 10 random sequences with lengths 10,15,20,... (increase by 5)
    random_device rd_gen;
    mt19937 rng(rd_gen());
    uniform_int_distribution<> hp_dist(0,1); // 0 -> H, 1 -> P

    vector<string> sequences;
    sequences.reserve(10);
    for (int i = 0; i < 10; ++i) {
        int len = 10 + 5 * i; // 10,15,20,...,55
        string s;
        s.reserve(len);
        for (int j = 0; j < len; ++j) {
            s += (hp_dist(rng) == 0 ? 'H' : 'P');
        }
        sequences.push_back(s);
    }


    for (auto &seq : sequences) {
        cout << "============================\n";
        auto t0 = chrono::high_resolution_clock::now();
        auto best_moves = hill_climb_with_restarts(seq, 12);
        auto t1 = chrono::high_resolution_clock::now();
        chrono::duration<double> dt = t1 - t0;
        
        print_folding(seq, best_moves);
        cout << "Elapsed: " << dt.count() << " s\n";
    }

    return 0;
}
