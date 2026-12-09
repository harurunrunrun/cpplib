#include "src/algorithm/matching/flow/adaptive_minimum_cost_b_flow.hpp"

#include <algorithm>
#include <chrono>
#include <iostream>
#include <random>
#include <string>
#include <vector>

using Wide = __int128;
using ll = long long;
using Solver = AdaptiveMinimumCostBFlow;

static void check(bool ok) {
    if (!ok) throw std::runtime_error("adaptive b-flow test failed");
}
static void verify(const Solver& solver, const MinimumCostBFlowResult& r) {
    check(r.flow.size() == solver.edges.size());
    std::vector<Wide> balance(solver.vertex_count);
    Wide cost = 0;
    for (std::size_t i = 0; i < r.flow.size(); ++i) {
        const auto& e = solver.edges[i];
        ll f = r.flow[i];
        check(e.lower <= f && f <= e.upper);
        balance[e.from] -= f; balance[e.to] += f;
        cost += Wide(f) * e.cost;
    }
    check(cost == r.cost);
    for (int i = 0; i < solver.vertex_count; ++i) check(balance[i] == solver.balance[i]);
}
static void test() {
    std::mt19937 rng(721);
    for (int it = 0; it < 10000; ++it) {
        int n = 1 + rng() % 5, m = rng() % 9;
        Solver a(n);
        for (int i = 0; i < m; ++i) {
            int u = rng() % n, v = rng() % n;
            ll l = int(rng() % 7) - 3, h = l + rng() % 3, c = int(rng() % 33) - 16;
            ll f = l + rng() % (h - l + 1);
            a.add_edge(u, v, l, h, c); a.add_balance(u, -f); a.add_balance(v, f);
        }
        if (it % 4 == 0) { a.add_balance(rng() % n, -1); a.add_balance(rng() % n, 1); }
        if (it % 17 == 0) a.add_balance(0, 1);
        std::optional<Wide> best;
        std::vector<ll> b(n);
        auto dfs = [&](auto&& self, int i, Wide cost) -> void {
            if (i == m) {
                if (b == a.balance && (!best || cost < *best)) best = cost;
                return;
            }
            const auto& e = a.edges[i];
            for (ll f = e.lower; f <= e.upper; ++f) {
                b[e.from] -= f; b[e.to] += f;
                self(self, i + 1, cost + Wide(f) * e.cost);
                b[e.from] += f; b[e.to] -= f;
            }
        };
        dfs(dfs, 0, 0);
        auto r = a.solve();
        check(bool(r) == bool(best));
        if (!r) continue;
        check(r->cost == *best); verify(a, *r);
        auto p = a.dual_potentials(r->flow);
        for (int i = 0; i < m; ++i) {
            const auto& e = a.edges[i];
            Wide c = Wide(e.cost) + p[e.from] - p[e.to];
            check(r->flow[i] == e.upper || c >= 0);
            check(r->flow[i] == e.lower || c <= 0);
        }
    }
    for (int it = 0; it < 500; ++it) {
        int n = 32 + rng() % 50;
        Solver a(n);
        for (int i = 0; i < 8 * n; ++i) {
            int u = rng() % n, v = rng() % n;
            ll cap = rng() % 100, c = int(rng() % 100001) - 50000;
            ll f = rng() % (cap + 1);
            a.add_edge(u, v, 0, cap, c); a.add_balance(u, -f); a.add_balance(v, f);
        }
        auto old = static_cast<const MinimumCostBFlow&>(a).solve(), r = a.solve();
        check(old && r && old->cost == r->cost); verify(a, *r);
        (void)a.dual_potentials(r->flow);
    }
    Solver extreme(2);
    extreme.add_edge(0, 1, 0, 1, std::numeric_limits<ll>::min());
    extreme.add_edge(1, 0, 0, 1, 0);
    check(extreme.solve()->cost == Wide(std::numeric_limits<ll>::min()));
    check(Solver(0).solve()->cost == 0);
    std::cout << "10000 exhaustive + 500 differential cases OK\n";
}
static void bench(const std::string& name, const Solver& a) {
    using Clock = std::chrono::steady_clock;
    std::vector<double> times[2];
    std::optional<Wide> answer;
    for (int i = 0; i < 5; ++i) for (int j = 0; j < 2; ++j) {
        int k = (i + j) % 2;
        auto start = Clock::now();
        auto r = k == 0 ? static_cast<const MinimumCostBFlow&>(a).solve() : a.solve();
        auto stop = Clock::now();
        check(bool(r)); verify(a, *r);
        if (answer) check(r->cost == *answer); else answer = r->cost;
        times[k].push_back(std::chrono::duration<double, std::milli>(stop - start).count());
    }
    for (auto& t : times) std::sort(t.begin(), t.end());
    std::cout << name << ' ' << a.vertex_count << ' ' << a.edges.size() << ' '
              << times[0][2] << ' ' << times[1][2] << '\n';
}
int main(int argc, char**) {
    test();
    if (argc == 1) return 0;
    std::mt19937 rng(9123);
    {
        int n = 24000, k = 12; Solver a(n);
        for (int i = 0; i < n; ++i) {
            int base = i / k * k;
            a.add_edge(i, base + (i + 1 - base) % k, 0, 1, i % k == 0 ? -100 : 1);
            for (int j = 0; j < 3; ++j) a.add_edge(i, rng() % n, 0, 1, 1000000000);
        }
        bench("clustered", a);
    }
    {
        int n = 4000; Solver a(n);
        for (int i = 0; i < n; ++i) for (int j = 0; j < 12; ++j)
            a.add_edge(i, rng() % n, 0, 1, int(rng() % 2001) - 1000);
        bench("random", a);
    }
    {
        int n = 5000; Solver a(n);
        for (int i = 0; i < n; ++i) {
            a.add_edge(i, (i + 1) % n, 0, 100, 0);
            for (int j = 0; j < 4; ++j) a.add_edge(i, rng() % n, 0, 100, rng() % 1000000);
        }
        bench("nonnegative", a);
    }
    {
        int n = 400, k = 20; Solver a(n);
        for (int i = 0; i < n; ++i) {
            int base = i / k * k;
            for (int j = 0; j < 5; ++j) a.add_edge(i, base + rng() % k, 0, 1, int(rng() % 2001) - 1000);
            if (base + k < n) a.add_edge(i, base + k + rng() % k, 0, 1, 10);
        }
        bench("SCC-chain", a);
    }
    {
        int n = 160; Solver a(n);
        for (int i = 0; i < n; ++i) {
            a.add_edge(i, (i + 1) % n, 0, 100, i == 0 ? -10000000 : 1);
            a.add_edge((i + 1) % n, i, 0, 100, 10);
        }
        bench("long-cycle", a);
    }
    {
        int n = 400; Solver a(2 * n);
        for (int i = 0; i < n; ++i) {
            a.set_balance(i, -1); a.set_balance(n + i, 1);
            a.add_edge(i, n + i, 0, 1, int(rng() % 100001));
            for (int j = 0; j < 24; ++j) a.add_edge(i, n + rng() % n, 0, 1, rng() % 100001);
        }
        bench("assignment", a);
    }
}
