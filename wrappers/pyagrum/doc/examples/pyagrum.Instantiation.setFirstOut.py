import pyagrum as gum

a, b = gum.RangeVariable("a", "a", 2), gum.RangeVariable("b", "b", 3)
i = gum.Instantiation()
i.add(a)
i.add(b)
i.setLast()
j = gum.Instantiation()
j.add(b)
i.setFirstOut(j)
print(i)
# <a:0|b:2>
