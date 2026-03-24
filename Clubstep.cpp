#include <bits/stdc++.h>
#define ll long long

using namespace std;

//we need a custom data structure to represent our states
struct Node {
    ll weight; //weight of the edge
    int parent;
    int edge_r; //the part 'r' where this transition occurred
    int head;   // replaced vector<int> children to save memory
    int nxts; // flat linked list for tree edges
};

vector<Node> tree;
vector<int> pstack;
vector<ll> pweight;

void dfs(int u, const vector<int>& qhead, const vector<int>& qnxt, const vector<int>& query_l, vector<ll>& ans) {
    pstack.push_back(u);
    //pweight tracks prefix sums of weights from the root down to the current node
    //this will make life SO much easier
    pweight.push_back(pweight.empty() ? 0 : pweight.back() + tree[u].weight);

    for (int qidx = qhead[u]; qidx != -1; qidx = qnxt[qidx]) {
        int l = query_l[qidx];
        
        // binary search to find the ancestor we can reach.
        // as we go up the tree, 'edge_r' decreases - so we can do this.
        // we want to stop at the node where all edges taken from 'u' up to it have edge_r >= l.
        int lo = 0, h = pstack.size() - 1, best = h;
        while (lo <= h) {
            int mid = lo + (h - lo) / 2;
            // mid == h means we dont take any edges up
            // otherwise we check if the edge going down from mid to mid+1 is valid (>= l)
            if (mid == (int)pstack.size() - 1 || tree[pstack[mid + 1]].edge_r >= l) {
                best = mid;
                h = mid - 1; //we want to be as close to the root as possible
            } else {
                lo = mid + 1;
            }
        }
        // total valid weight from 'best' down to 'u'
        ans[qidx] = pweight.back() - pweight[best];
    }

    for (int v = tree[u].head; v != -1; v = tree[v].nxts) {
        dfs(v, qhead, qnxt, query_l, ans);
    }

    pweight.pop_back();
    pstack.pop_back();
}

void solve() {
	//usually i do stuff very shoddily but cos the problems hard, I decided
	//to take it a bit more seriously. One can answer all possible queries
	//by just looking at (r,x) and how it transitions downwards from n to 1
	//this tree structure we then create, gives us enough information
	//as we just need to check when r < l at some point and yeah we done add up the weights
	//prefix sums to deal with weights will be a good idea. 
    int n;
    if (!(cin >> n)) return;
    vector<ll> a(n + 1);
    for (int i = 1; i <= n; i++) cin >> a[i];

    int q;
    cin >> q;
    
    vector<vector<pair<ll, int>>> qbyr(n + 2);
    vector<int> query_l(q);
    for (int i = 0; i < q; i++) {
        ll l, r, x;
        cin >> l >> r >> x;
        query_l[i] = l;
        qbyr[r].push_back({x, i});
    }

    vector<pair<ll, int>> currstate;
    priority_queue<pair<ll, int>> newq;
    vector<int> query_node(q); 

    for (int r = n; r >= 1; r--) {
        if (!qbyr[r].empty()) {
            sort(qbyr[r].begin(), qbyr[r].end());
            for (size_t i = 0; i < qbyr[r].size(); ) {
                ll x = qbyr[r][i].first;
                int new_node = tree.size();
                tree.push_back({0, -1, 0, -1, -1});
                while (i < qbyr[r].size() && qbyr[r][i].first == x) {
                    query_node[qbyr[r][i].second] = new_node;
                    i++;
                }
                newq.push({x, new_node});
            }
        }

        vector<pair<ll, int>> to_process;
        while (!currstate.empty() && currstate.back().first > a[r]) {
            to_process.push_back(currstate.back());
            currstate.pop_back();
        }
        reverse(to_process.begin(), to_process.end());

        vector<pair<ll, int>> pq_process;
        while (!newq.empty() && newq.top().first > a[r]) {
            pq_process.push_back(newq.top());
            newq.pop();
        }
        reverse(pq_process.begin(), pq_process.end());

        vector<pair<ll, int>> extracted;
        size_t i = 0, j = 0;
        while (i < to_process.size() || j < pq_process.size()) {
            if (i == to_process.size()) extracted.push_back(pq_process[j++]);
            else if (j == pq_process.size()) extracted.push_back(to_process[i++]);
            else if (to_process[i].first < pq_process[j].first) extracted.push_back(to_process[i++]);
            else extracted.push_back(pq_process[j++]);
        }

        vector<pair<ll, int>> nxtstate;
        for (auto& p : extracted) {
            ll x = p.first;
            int u = p.second;
            
            ll ops = (x - a[r] + 1) / 2;
            ll new_x = x - ops;
            ll weight = ops * r;

            if (!nxtstate.empty() && nxtstate.back().first == new_x) {
                int v = nxtstate.back().second;
                tree[u].parent = v;
                tree[u].weight = weight;
                tree[u].edge_r = r;
                tree[u].nxts = tree[v].head;
                tree[v].head = u;
            } else {
                int v = tree.size();
                tree.push_back({0, -1, 0, -1, -1});
                nxtstate.push_back({new_x, v});
                tree[u].parent = v;
                tree[u].weight = weight;
                tree[u].edge_r = r;
                tree[u].nxts = tree[v].head;
                tree[v].head = u;
            }
        }

        for (auto& nxt : nxtstate) {
            if (!currstate.empty() && currstate.back().first == nxt.first) {
                int u = nxt.second;
                int v = currstate.back().second;
                tree[u].parent = v;
                tree[u].weight = 0;
                tree[u].edge_r = r;
                tree[u].nxts = tree[v].head;
                tree[v].head = u;
            } else {
                currstate.push_back(nxt);
            }
        }
    }

    while (!newq.empty()) {
        currstate.push_back(newq.top());
        newq.pop();
    }

    int root = tree.size();
    tree.push_back({0, -1, 0, -1, -1});
    for (auto& p : currstate) {
        int u = p.second;
        if (tree[u].parent == -1) {
            tree[u].parent = root;
            tree[u].weight = 0;
            tree[u].edge_r = 0;
            tree[u].nxts = tree[root].head;
            tree[root].head = u;
        }
    }

   	vector<int> qhead(tree.size(), -1);
    vector<int> qnxt(q, -1);
    for (int i = 0; i < q; i++) {
        int u = query_node[i];
        qnxt[i] = qhead[u];
        qhead[u] = i;
    }

    vector<ll> ans(q, 0);
    dfs(root, qhead, qnxt, query_l, ans);

    for (int i = 0; i < q; i++) {
        cout << ans[i] << "\n";
    }
}

int main() {
    ios::sync_with_stdio(0);
    cin.tie(0);
    solve();
    return 0;
}