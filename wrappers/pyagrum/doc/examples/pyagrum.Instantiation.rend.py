import pyagrum as gum

a, b = gum.RangeVariable("a", "a", 2), gum.RangeVariable("b", "b", 3)
i = gum.Instantiation()
i.add(a)
i.add(b)
i.setLast()
n = 0
while not i.rend():
  n += 1
  i.dec()
n
# 6
