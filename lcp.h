#pragma once
#include <bits/stdc++.h>
using namespace std;

size_t DICT_SIZE = 1<<16;
std::mt19937_64 rng(12345);
vector<uint64_t> dict(DICT_SIZE);

struct node { uint64_t id, count; bool operator==(const node&) const = default; };
vector<node> nodes;

struct record {
    uint64_t prio, size, level, hash, offset, len; 
    span<node> blk() { return span<node>{nodes.data() + offset, len}; }
    bool eq(const span<node>& seq) { return ranges::equal(blk(), seq); }
};
vector<record> records(1);

record& rec(node& n) { return records[n.id]; }
int64_t sz(node n) { return rec(n).size * n.count; }

void rehash() {
    std::fill(dict.begin(), dict.end(), 0);
    for (size_t i = 1; i < records.size(); i++) {
        auto pos = records[i].hash & (DICT_SIZE-1), inc = (records[i].hash % 17)|1;
        while (dict[pos] != 0) pos = (pos + inc) & (DICT_SIZE-1);
        dict[pos] = i;
    }
}

array<node, 256> charsmap{};
void rebuild() { DICT_SIZE *= 2; dict.resize(DICT_SIZE); rehash(); }

node make(span<node> block) {
    if (records.size() >= DICT_SIZE / 4) rebuild();
    uint64_t hash = 0;
    for (auto n : block)
        hash=(hash^(n.count ? rec(n).prio : n.id))*0x9E3779B185EBCA87ULL,
        hash=(hash^n.count)*0xC2B2AE3D27D4EB4FULL;
    hash ^= hash >> 33, hash *= 0xff51afd7ed558ccdULL, hash ^= hash << 33;
    auto pos = hash & (DICT_SIZE-1), inc = (hash % 17)|1;
    while (dict[pos] != 0 && !(records[dict[pos]].hash == hash && records[dict[pos]].eq(block)))
        pos = (pos + inc) & (DICT_SIZE-1);
    if (dict[pos] == 0) {
        uint64_t size = 0, height = 0;
        if (block.size() == 0) size = 0;
        else if (block[0].count != 0) {
            height = records[block[0].id].level + 1;
            for (node n: block) size += records[n.id].size * n.count;
        } else size = 1;
        dict[pos] = records.size();
        records.push_back({rng(), size, height, hash, nodes.size(), block.size()});
        nodes.insert(nodes.end(), block.begin(), block.end());
    }
    return {dict[pos], 1};
}

node EMPTY = make(span<node>{});

node get_leaf(unsigned char c) {
    if (charsmap[c].count == 0) {
        node n{c, 0};
        charsmap[c] = make({&n, 1});
    }
    return charsmap[c];
}

ostream& operator <<(ostream& os, node& n) {
    if (n.count == 0) os << (char)n.id;
    else for (int i=0; i<n.count; i++) for (auto ch: rec(n).blk()) os << ch;
    return os;
}

void GC(node& root) {
    vector<uint64_t>& mark = dict;
    std::fill(mark.begin(), mark.begin() + records.size(), 0);
    mark[root.id] = mark[EMPTY.id] = 1;
    for (int64_t i = records.size()-1; i > 0; --i)
        if (mark[i]) for (auto& n : records[i].blk()) if (n.count) mark[n.id] = 1;
    int pos = 0, bpos = 0;
    for (size_t i = 1; i < records.size(); i++) {
        if (mark[i]) mark[i] = ++pos; else continue;
        records[mark[i]] = records[i];
        records[mark[i]].offset = bpos;
        for (node& n: records[i].blk())
            nodes[bpos++] = {n.count ? mark[n.id] : n.id, n.count};
    }
    records.resize(pos+1), nodes.resize(bpos);
    root.id = mark[root.id], EMPTY.id = mark[EMPTY.id];
    std::fill(charsmap.begin(), charsmap.end(), node{});
    rehash();
}

void parse(vector<node>& seq, size_t start = 0) {
    int pos=start, cut=start, bpos=start;
    for (int i = start+1; i < seq.size(); i++) {
        if (seq[i] == EMPTY) continue;
        if (seq[i].id != seq[pos].id) seq[++pos] = seq[i];
        else seq[pos].count += seq[i].count;
    }
    for (size_t i = start+1; i <= pos+1; i++)
        if (i == pos+1 || i != pos && rec(seq[i-1]).prio < rec(seq[i]).prio && 
            rec(seq[i]).prio > rec(seq[i+1]).prio)
            seq[bpos++] = make({seq.begin()+cut, i-cut}), cut = i;
    seq.resize(bpos);
}

size_t getlastlevel(vector<node>& seq) {
    auto lvl = rec(seq.back()).level;
    int64_t start = seq.size() - 1;
    while (start > 0 && rec(seq[start-1]).level == lvl) start--;
    return start;
}

node build(vector<node>& seq) {
    if (seq.size() == 0) return EMPTY;
    while (seq.size() > 1) parse(seq);
    while (seq[0].count==1 && rec(seq[0]).level>0 && rec(seq[0]).len==1)
        seq[0] = records[seq[0].id].blk()[0];
    return seq[0];
}

node make(const string& s) {
    vector<node> seq;
    seq.reserve(s.size());
    for (unsigned char c: s) {
        auto leaf = get_leaf(c);
        if (seq.size() > 0 && seq.back().id == leaf.id) seq.back().count++;
        else seq.push_back(leaf);
    }
    return build(seq);
}

pair<node, uint64_t> split_by_size(span<node> seq, int64_t size, vector<node>& lv, vector<node>& rv) {
    int64_t i = 0;
    while (i < seq.size() && sz(seq[i]) <= size)
        size -= sz(seq[i]), i++;
    assert (i < seq.size());
    uint64_t div = size / rec(seq[i]).size;
    lv.insert(lv.end(), seq.begin(), seq.begin()+i);
    if (div > 0) lv.push_back({seq[i].id, div});
    rv.insert(rv.end(), seq.rbegin(), seq.rbegin() + (seq.size()-i-1));
    if (seq[i].count-div-1 > 0) rv.push_back({seq[i].id, seq[i].count-div-1});
    return {node{seq[i].id, 1}, size - div*rec(seq[i]).size};
}

node split_last(vector<node>& seq) {
    if (seq.size() == 0) return EMPTY;
    node n{seq.back().id, 1};
    if (--seq.back().count == 0) seq.pop_back();
    return n;
}

node build_profile(vector<node>& left, vector<node>& right) {
    if (left.size() + right.size() == 0) return EMPTY;
    while (left.size() > 1 || right.size() > 0) {
        int lvl = rec(left.size() ? left.back() : right.back()).level;
        while (right.size() && rec(right.back()).level == lvl)
            left.push_back(right.back()), right.pop_back();
        parse(left, getlastlevel(left));
    }
    return build(left);
}

template<int times, bool rev>
void expand(vector<node>& seq) {
    array<node, times> nodes;
    for (node& n: nodes) n = split_last(seq);
    for (node& n: nodes | views::reverse) {
        auto blk = rec(n).blk();
        if (rev) seq.insert(seq.end(), blk.rbegin(), blk.rend());
        else seq.insert(seq.end(), blk.begin(), blk.end());
    }
}

pair<node, node> align(node x, node y) {
    if (x.count > 1) x = make({&x, 1});
    if (y.count > 1) y = make({&y, 1});
    while (rec(x).level < rec(y).level) x = make({&x, 1});
    while (rec(y).level < rec(x).level) y = make({&y, 1});
    return {x, y};
}

node make_streamed(const string& s) {
    static vector<node> seq, E;
    seq.clear(), E.clear();
    auto r = [&](int i) -> const record& { return rec(seq[seq.size() - i]); };
    auto parse_last = [&]() {
        int64_t start = getlastlevel(seq);
        seq[start] = make({seq.begin()+start, seq.size()-start});
        seq.resize(start+1);
        if (start && seq[start].id == seq[start-1].id)
            seq[start-1].count += seq[start].count, seq.pop_back();
    };
    auto p_build = [&](this auto&& self) -> void {
        if (seq.size() >= 3 && r(1).level == r(3).level &&
            r(1).prio < r(2).prio && r(2).prio > r(3).prio) {
            auto n1 = seq.back(); seq.pop_back();
            auto n2 = seq.back(); seq.pop_back();
            parse_last(), self();
            seq.push_back(n2), seq.push_back(n1);
        }
    };
    for (unsigned char c: s) {
        auto leaf = get_leaf(c);
        if (seq.size() > 0 && seq.back().id == leaf.id) seq.back().count++;
        else seq.push_back(leaf), p_build();
    }
    return build_profile(seq, E);
}

node merge(node x, node y) {
    if (x == EMPTY) return y;
    if (y == EMPTY) return x;
    static vector<node> left, right;
    left.clear(), right.clear();
    left.push_back(x), right.push_back(y);
    while (rec(left.back()).level > 0) expand<2, false>(left);
    while (rec(right.back()).level > 0) expand<2, true>(right);
    return build_profile(left, right);
}

pair<node, node> split(node n, uint64_t size) {
    assert(0 <= size && size <= sz(n));
    if (size == 0) return {EMPTY, n};
    if (size == sz(n)) return {n, EMPTY};
    if (n.count > 1) n = make({&n, 1});
    static vector<node> left, right, E;
    left.clear(), right.clear(), E.clear();
    while (rec(n).level > 0) {
        tie(n, size) = split_by_size(rec(n).blk(), size, left, right);
        if (rec(n).level == 0) break;
        expand<2, false>(left);
        expand<2, true>(right);
    }
    right.push_back(n);
    return {build_profile(left, E), build_profile(E, right)};
}

uint64_t lcp(node x, node y) {
    if (x == EMPTY || y == EMPTY) return 0;
    tie(x, y) = align(x, y);
    if (x.id == y.id) return min(sz(x), sz(y));
    if (rec(x).level == 0 && rec(y).level == 0) return 0;
    static vector<node> vx, vy;
    vx.clear(), vy.clear();
    vx.push_back(x), vy.push_back(y);
    uint64_t size = 0;
    while (true) {
        expand<3, true>(vx);
        expand<3, true>(vy);
        while (vx.size() > 0 && vy.size() > 0) {
            if (vx.back().id != vy.back().id) break;
            auto cnt = min(vx.back().count, vy.back().count);
            size += rec(vx.back()).size * cnt;
            vx.back().count -= cnt, vy.back().count -= cnt;
            if (vx.back().count == 0) vx.pop_back();
            if (vy.back().count == 0) vy.pop_back();
        }
        if (vx.size() == 0 || vy.size() == 0 || rec(vx.back()).level == 0) break;
    }
    return size;
}
