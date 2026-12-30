import pyagrum as gum

bn = gum.fastBN("A->B")
bnmin, bnmax = gum.BayesNet(bn), gum.BayesNet(bn)
bnmin.cpt("A").fillWith([0.6, 0.6])  # the lower bounds of A sum to more than 1
bnmax.cpt("A").fillWith([0.8, 0.8])
cn = gum.CredalNet(bnmin, bnmax)
cn.srcCredalSets()[cn.idFromName("A")][0]  # no vertex: checkCredalSets() and the inferences raise InvalidArgument
# []
cn.setAllIntervals("A", [0.2, 0.6], [0.4, 0.8])
cn.checkCredalSets()  # no error now
