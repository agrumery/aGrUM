import pyagrum as gum

bn = gum.fastBN("A->B")
bnmin, bnmax = gum.BayesNet(bn), gum.BayesNet(bn)
bnmin.cpt("A").fillWith([0.2, 0.6])
bnmax.cpt("A").fillWith([0.4, 0.8])
bnmin.cpt("B")[:] = [[0.1, 0.7], [0.5, 0.3]]
bnmax.cpt("B")[:] = [[0.3, 0.9], [0.7, 0.5]]
cn = gum.CredalNet(bnmin, bnmax)
print(cn)  # str of a credal network: its summary
# CredalNet{nodes: 2, arcs: 1, domainSize: 4, vertices: 6 (max 2 per row)}
print(cn.verticesToString())
#
# A:Range([0,1])
# <> : [[0.2 , 0.8] , [0.4 , 0.6]]
#
# B:Range([0,1])
# <A:0> : [[0.1 , 0.9] , [0.3 , 0.7]]
# <A:1> : [[0.5 , 0.5] , [0.7 , 0.3]]
