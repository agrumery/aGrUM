import pyagrum as gum

a, b = gum.LabelizedVariable("a", "a", ["0", "1"]), gum.LabelizedVariable("b", "b", ["0", "1", "2"])
i = gum.Instantiation()
i.add(a)
i.add(b)
print(i.variable(1))
# b:Labelized({0|1|2})
