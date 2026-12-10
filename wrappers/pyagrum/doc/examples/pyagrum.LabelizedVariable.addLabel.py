import pyagrum as gum

c = gum.LabelizedVariable("c", "color", [])
c.addLabel("red").addLabel("green")
print(c)
# c:Labelized({red|green})
