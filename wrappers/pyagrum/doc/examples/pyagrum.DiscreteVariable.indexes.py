import pyagrum as gum

x = gum.DiscretizedVariable("x", "x", [0, 1, 5, 10])
x.indexes([0.5, 1, 7.2, 10]).tolist()
# [0, 1, 2, 2]
