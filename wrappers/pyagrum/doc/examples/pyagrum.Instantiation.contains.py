import pyagrum as gum

a, b = gum.RangeVariable("a", "a", 2), gum.RangeVariable("b", "b", 3)
i = gum.Instantiation()
i.add(a)
i.add(b)
i.contains(a)
# True
i.contains(gum.RangeVariable("c", "c", 2))
# False
