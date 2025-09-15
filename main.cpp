#include <iostream>
#include <fstream>
#include <unordered_map>
#include <vector>
#include "json.hpp"  

using json = nlohmann::json;
using namespace std;

struct Transition {
    int to;
    char write;
    char dir;
};

struct Key {
    int state;
    char read;
    bool operator==(const Key &o) const { return state == o.state && read == o.read; }
};

struct KeyHash {
    size_t operator()(const Key &k) const {
        return hash<int>()(k.state) ^ (hash<char>()(k.read) << 1);
    }
};

int main(int argc, char* argv[]) {
    if (argc < 4) {
        cerr << "Uso: " << argv[0] << " maquina.json entrada.txt saida.txt\n";
        return 1;
    }

    // ----- carregar máquina -----
    ifstream f(argv[1]);
    json spec; f >> spec;
    int initial = spec["initial"];
    vector<int> finals = spec["final"];
    char white = spec["white"].get<string>()[0];

    unordered_map<Key, Transition, KeyHash> delta;
    for (auto &t : spec["transitions"]) {
        Key k{t["from"], t["read"].get<string>()[0]};
        delta[k] = {t["to"], t["write"].get<string>()[0], t["dir"].get<string>()[0]};
    }

    // ----- fita inicial -----
    ifstream in(argv[2]);
    string tape; getline(in, tape); in.close();
    if (tape.empty()) tape = string(1, white);

    tape = string(100, white) + tape + string(100, white);
    int head = 100, state = initial;
    bool accepted = false;

    // ----- simulação -----
    while (true) {
        char sym = tape[head];
        Key k{state, sym};
        if (!delta.count(k)) break;

        auto tr = delta[k];
        tape[head] = tr.write;
        state = tr.to;
        head += (tr.dir == 'R' ? 1 : -1);

        if (find(finals.begin(), finals.end(), state) != finals.end()) {
            accepted = true;
            break;
        }
    }

    // ----- salvar saída -----
    int l = 0, r = tape.size()-1;
    while (l < (int)tape.size() && tape[l] == white) l++;
    while (r >= 0 && tape[r] == white) r--;

    ofstream out(argv[3]);
    if (l > r) out << white;
    else out << tape.substr(l, r-l+1);
    out.close();

    // ----- resultado -----
    cout << (accepted ? 1 : 0) << endl;
}