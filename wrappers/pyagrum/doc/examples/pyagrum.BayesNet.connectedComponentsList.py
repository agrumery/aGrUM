import pyagrum as gum

bn = gum.fastBN("A->B;C->D;E")
ccl = bn.connectedComponentsList()  # index of the component -> set of its nodes
sorted(sorted(component) for component in ccl.values())
# [[0, 1], [2, 3], [4]]
