import pyagrum as gum

p = gum.Tensor()
p.empty()
# True
p.add(gum.RangeVariable("a", "a", 2))
p.empty()
# False
