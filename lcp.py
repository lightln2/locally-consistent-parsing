import typing, itertools, random

dict, levels, sizes = {}, {}, {}

class Leaf(typing.NamedTuple):
    char: str
    def size(self): return 1
    def level(self): return -1
    def __str__(self): return self.char

class Node(typing.NamedTuple):
    id: int
    count: int
    def size(self): return sizes[self.id] * self.count
    def level(self): return levels[self.id]
    def block(self): return list(dict[self.id])
    def __str__(self): return "".join(map(str, self.block()))*self.count

def make(blk):
    blk = tuple(blk)
    if blk not in dict:
        id = random.getrandbits(64)
        while id in dict: id = random.getrandbits(64)
        dict[blk],dict[id] = id,blk
        levels[id] = blk[0].level() + 1 if blk else 0
        sizes[id] = sum(s.size() for s in blk)
    return Node(dict[blk], 1)

EMPTY = make([])

def parse(seq):
    seq = [n for n in seq if n != EMPTY]
    seq = [Node(id, sum(n.count for n in group))
        for id,group in itertools.groupby(seq, key=lambda n: n.id)]
    cuts = [0] + [i for i in range(1, len(seq)-1)
        if seq[i-1] < seq[i] > seq[i+1]] + [len(seq)]
    return [make(seq[a:b]) for a,b in itertools.pairwise(cuts)]

def build(seq):
    while len(seq) > 1: seq = parse(seq)
    while len(seq)==1 and seq[0].level()>0 and len(seq[0].block())==1:
        seq=seq[0].block()
    return seq[0] if seq else EMPTY

def string_to_tree(s):
    return build([make([Leaf(c)]) for c in s])

def split_by_size(seq, size):
    if not seq or size < 0: return [], EMPTY, seq, size
    for i, node in enumerate(seq):
        if size < node.size(): break
        size -= node.size()
    else:
        return seq, EMPTY, [], 0
    lt, rt = seq[:i], seq[i+1:]
    q, r = divmod(size, node.size() // node.count)
    if q > 0: lt.append(Node(node.id, q))
    if q+1 < node.count: rt.insert(0, Node(node.id, node.count-q-1))
    return lt, Node(node.id, 1), rt, r

def split_first(seq, k):
    _, x, seq, _ = split_by_size(seq, 0)
    return (x, seq) if k==1 else (x, *split_first(seq, k-1))

def split_last(seq, k):
    *p, seq, = split_first(seq[::-1], k)
    return seq[::-1], *p[::-1]

def align(x, y):
    if x.count > 1 or x.level() < y.level(): return align(make([x]), y)
    if y.count > 1 or y.level() < x.level(): return align(x, make([y]))
    return x,y

def _merge(px, x, y, py):
    if x.level() == 0: return [px, x, y, py]
    lt, px, x = split_last(px.block() + x.block(), 2)
    y, py, rt = split_first(y.block() + py.block(), 2)
    return parse(lt + _merge(px, x, y, py) + rt)

def merge(x, y):
    return build(_merge(EMPTY, *align(x, y), EMPTY))

def _split(px, x, n, y, py, size):
    if n.level() == 0: return [px, x], [n, y, py]
    l,n,r,size = split_by_size(n.block(), size)
    l, px, x = split_last(px.block() + x.block() + l, 2)
    y, py, r = split_first(r + y.block() + py.block(), 2)
    lt, rt = _split(px, x, n, y, py, size)
    return parse(l + lt), parse(rt + r)

def split(node, size):
    l, r = _split(EMPTY, EMPTY, make([node]), EMPTY, EMPTY, size)
    return build(l), build(r)

def _lcp(xs, ys):
    size = 0
    for x,y in zip(xs,ys):
        if x.id == y.id: size += min(x.size(), y.size())
        if x != y: break
    if not xs or xs[0].level() == 0: return size

    def expand(seq):
        _,_,seq,_ = split_by_size(seq, size-1)
        *seq,_ = split_first(seq, 3)
        return [n for x in seq for n in x.block()]

    return size + _lcp(expand(xs), expand(ys))

def lcp(x, y):
    x, y = align(x, y)
    return _lcp([x], [y])
