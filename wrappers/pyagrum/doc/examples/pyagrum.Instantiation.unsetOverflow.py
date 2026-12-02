import pyagrum as gum

a, b = gum.RangeVariable("a", "a", 2), gum.RangeVariable("b", "b", 3)
i = gum.Instantiation()
i.add(a)
i.add(b)
i.setLast()
i.inc()
i.inOverflow()
# True
i.unsetOverflow()
i.inOverflow()
# False
