# Simple Locally Consistent Parse Trees

Can we concatenate two strings efficiently and still test them for equality in constant time?

The key is to give equal strings the same tree, regardless of how we built them. Within a single dictionary, we can compare two strings exactly by comparing their root handles.

This repository contains two implementations of *Locally Consistent Parse Trees*.

- [lcp.py](lcp.py) is the recursive reference implementation in fewer than 100 lines of Python.
- [lcp.h](lcp.h) is an iterative implementation of the main operations in C++23. It also supports incremental parsing during construction and garbage collection for a single root. An optimised version was used to solve [Codeforces 580E — Kefa and Watch](https://codeforces.com/problemset/problem/580/E).

## Python

Requires Python 3.10 or later. No external dependencies.

```python
from lcp import string_to_tree, split, merge, lcp

s = string_to_tree("abracadabra")
a, b = split(s, 4)
assert str(a) == "abra" and str(b) == "cadabra"
assert merge(a, b) == s

t = merge(a, a)
assert t == string_to_tree("abraabra")
assert lcp(s, t) == 4
assert str(s) == "abracadabra"
```

## C++

Save this example as `example.cpp`.

```cpp
#include "lcp.h"

int main() {
    auto s = make("abracadabra");
    auto [a, b] = split(s, 4);
    assert(merge(a, b) == s);

    auto t = merge(a, a);
    assert(t == make_streamed("abraabra"));
    assert(lcp(s, t) == 4);
    std::cout << s << '\n';
}
```

With GCC 14 or later, run

```sh
g++ -std=c++23 -O2 example.cpp -o example
./example
```

## How it works

Each level is a sequence of pairs `(id, count)`. We group consecutive equal IDs into runs, then start a block at the first run and at each strict local maximum of the random priorities. Identical blocks receive the same ID. We repeat until only one node remains.

When two strings are concatenated, only a few blocks near the join can change at each level. This lets us reuse most of both trees. Splitting uses the same observation. To find the longest common prefix, we skip matching nodes and descend into the first few remaining nodes on each side.

| Operation | Python | C++ | Expected time |
| --- | --- | --- | --- |
| Build from input | `string_to_tree(s)` | `make(s)` | O(N) |
| Length | `x.size()` | `sz(x)` | O(1) |
| Exact equality | `x == y` | `x == y` | O(1) |
| Concatenate | `merge(x, y)` | `merge(x, y)` | O(log N) |
| Split after the first k characters | `split(x, k)` | `split(x, k)` | O(log N) |
| Length of the longest common prefix | `lcp(x, y)` | `lcp(x, y)` | O(log N) |

Here N is the total input length. The analysis assumes random priorities, inputs independent of those priorities and expected constant-time dictionary access per word of a key. Dictionary resizing is amortized. Equality is exact even when hashes collide.

## Memory and persistence

The implementation is fully persistent. Splitting and concatenation preserve their inputs. Both implementations share identical blocks and retain them in a global dictionary, even after the caller drops the corresponding handles.

In C++, call `GC(root)` when only one string needs to survive.
It compacts the dictionary, updates `root` in place and invalidates
all other handles. Garbage collection is omitted from the Python
implementation for simplicity.
