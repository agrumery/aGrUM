import pyagrum as gum

bn = gum.fastBN("A->B")
bnmin, bnmax = gum.BayesNet(bn), gum.BayesNet(bn)
bnmin.cpt("A").fillWith([0.2, 0.6])
bnmax.cpt("A").fillWith([0.4, 0.8])
bnmin.cpt("B")[:] = [[0.1, 0.7], [0.5, 0.3]]
bnmax.cpt("B")[:] = [[0.3, 0.9], [0.7, 0.5]]
cn = gum.CredalNet(bnmin, bnmax)
# intervalToCredal is deprecated after 3.5.1: the vertices are computed when they are needed
sorted(cn.srcCredalSets()[cn.srcBN().idFromName("A")][0])  # the vertices of the credal set of A
# [[0.2, 0.8], [0.4, 0.6]]
