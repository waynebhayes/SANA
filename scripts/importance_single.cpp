// Standalone HubAlign style Importance for ONE network.
// Port of SANA src/measures/localMeasures/Importance.cpp (getImportances),
// with the "keep weights" fix: removed nodes and edges keep their weight.
// Averages the max-normalized importance over random shuffles of node order, like SANA.
// Usage: importance_single graph.el [numShuffles=30] [rngSeed]  > out.txt
#include <algorithm>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <random>
#include <sstream>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <vector>
using namespace std;

const unsigned DEG = 10;  // HubAlign degree cutoff, same as SANA

vector<double> getImportances(const vector<vector<unsigned>>& adj) {
    unsigned n = adj.size();
    vector<vector<double>> edgeWeights(n, vector<double>(n, 0));
    for (unsigned u = 0; u < n; u++)
        for (unsigned v : adj[u]) edgeWeights[u][v] = 1;
    vector<double> nodeWeights(n, 0);
    vector<vector<unsigned>> adjLists = adj;       // shrinks as nodes are removed
    vector<unsigned> degrees(n);                   // original degrees (SANA behavior)
    for (unsigned i = 0; i < n; i++) degrees[i] = adj[i].size();

    vector<unsigned> nodes(n);
    for (unsigned i = 0; i < n; i++) nodes[i] = i;
    sort(nodes.begin(), nodes.end(), [&](unsigned i, unsigned j) { return degrees[i] < degrees[j]; });
    vector<unsigned> order;
    for (unsigned u : nodes) {
        if (degrees[u] > DEG) break;
        order.push_back(u);
    }
    if (order.size() == n) throw runtime_error("every node has degree <= DEG");

    for (unsigned u : order) {
        if (degrees[u] == 1) {                     // rule 1: weight goes to the neighbor node
            for (unsigned v : adjLists[u]) nodeWeights[v] += nodeWeights[u] + edgeWeights[u][v];
        } else {                                   // rule 2: weight split over neighbor pairs
            double uWeight = nodeWeights[u];
            for (unsigned v : adjLists[u]) uWeight += edgeWeights[u][v];
            double k = adjLists[u].size();
            for (size_t i = 0; i < adjLists[u].size(); i++)
                for (size_t j = i + 1; j < adjLists[u].size(); j++) {
                    unsigned v1 = adjLists[u][i], v2 = adjLists[u][j];
                    double inc = uWeight / ((k * (k - 1)) / 2.0);
                    edgeWeights[v1][v2] += inc;
                    edgeWeights[v2][v1] += inc;
                }
        }
        for (unsigned v : adjLists[u]) {
            auto& L = adjLists[v];
            L.erase(remove(L.begin(), L.end(), u), L.end());
        }
        // FIX: SANA originally zeroed nodeWeights[u] and u's edge weights here. We keep them.
    }

    vector<double> res(n);
    double maxim = 0;
    for (unsigned u = 0; u < n; u++) {
        double edgeWeightSum = 0;
        for (unsigned v : adj[u]) edgeWeightSum += edgeWeights[u][v];   // original edges only
        res[u] = nodeWeights[u] + edgeWeightSum;
        maxim = max(maxim, res[u]);
    }
    for (double& x : res) x /= maxim;              // normalize by the max, like SANA
    return res;
}

int main(int argc, char* argv[]) {
    if (argc < 2 || argc > 4) {
        cerr << "usage: " << argv[0] << " graph.el [numShuffles=30] [rngSeed]\n";
        return 1;
    }
    unsigned numShuffles = argc >= 3 ? stoul(argv[2]) : 30;
    unsigned long seed = argc >= 4 ? stoul(argv[3]) : random_device{}();
    cerr << "RNG seed: " << seed << "\n";
    mt19937 rng(seed);

    ifstream in(argv[1]);
    if (!in) { cerr << "Error: cannot open " << argv[1] << "\n"; return 1; }
    unordered_map<string, unsigned> id;
    vector<string> names;
    vector<pair<unsigned, unsigned>> edges;
    string line, a, b;
    auto getId = [&](const string& s) {
        auto it = id.find(s);
        if (it != id.end()) return it->second;
        id[s] = names.size(); names.push_back(s); return (unsigned)names.size() - 1;
    };
    while (getline(in, line)) {
        istringstream ss(line);
        if (!(ss >> a >> b)) continue;
        if (a == b) continue;                       // skip self loops
        unsigned u = getId(a), v = getId(b);
        edges.push_back({u, v});
    }
    unsigned n = names.size();
    if (n == 0) { cerr << "Error: no edges read\n"; return 1; }

    vector<double> avg(n, 0);
    vector<unsigned> perm(n);
    for (unsigned s = 0; s < numShuffles; s++) {
        for (unsigned i = 0; i < n; i++) perm[i] = i;
        shuffle(perm.begin(), perm.end(), rng);    // perm[original] = shuffled id
        vector<vector<unsigned>> adj(n);
        for (auto& e : edges) {
            unsigned u = perm[e.first], v = perm[e.second];
            if (find(adj[u].begin(), adj[u].end(), v) != adj[u].end()) continue;  // skip duplicates
            adj[u].push_back(v); adj[v].push_back(u);
        }
        vector<double> imp = getImportances(adj);
        for (unsigned i = 0; i < n; i++) avg[i] += imp[perm[i]];
    }
    for (unsigned i = 0; i < n; i++) cout << names[i] << "\t" << avg[i] / numShuffles << "\n";
    return 0;
}
