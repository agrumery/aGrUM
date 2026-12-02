import pyagrum as gum

a, b = gum.RangeVariable("a", "a", 2), gum.RangeVariable("b", "b", 3)
p = gum.Tensor().add(a).add(b).fillWith([1, 2, 3, 4, 5, 6])
q = p.reorganize(["b", "a"])
q.names
# ('b', 'a')
q[{"a": 1, "b": 2}] == p[{"a": 1, "b": 2}]
# True
