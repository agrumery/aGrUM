import pyagrum as gum

bn = gum.fastBN("A->B->C<-D;A->D")
order = gum.JunctionTreeGenerator().eliminationOrder(bn)
sorted(order) == sorted(bn.nodes())
# True

# a partial order (ids or names of the variables): C is eliminated first
order = gum.JunctionTreeGenerator().eliminationOrder(bn, [["C"], ["A", "B", "D"]])
bn.variable(order[0]).name()
# 'C'

# a Markov random field is triangulated through its graph
mrf = gum.fastMRF("A--B--C;C--D;D--A")
sorted(gum.JunctionTreeGenerator().eliminationOrder(mrf)) == sorted(mrf.nodes())
# True
