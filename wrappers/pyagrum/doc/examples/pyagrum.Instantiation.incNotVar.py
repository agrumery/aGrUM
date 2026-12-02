import pyagrum as gum

a, b = gum.RangeVariable("a", "a", 2), gum.RangeVariable("b", "b", 3)
i = gum.Instantiation()
i.add(a)
i.add(b)
i.incNotVar(a)  # all the variables except a
print(i)
# <a:0|b:1>
