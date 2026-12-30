import pyagrum as gum

bn = gum.fastBN("A[3]->B")
bnmin, bnmax = gum.BayesNet(bn), gum.BayesNet(bn)
bnmin.cpt("A").fillWith([0.1, 0.2, 0.3])
bnmax.cpt("A").fillWith([0.3, 0.4, 0.5])
cn = gum.CredalNet(bnmin, bnmax)
cn.idFromName("A") == bn.idFromName("A")
# True
