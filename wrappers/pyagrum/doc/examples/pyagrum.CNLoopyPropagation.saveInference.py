import pyagrum as gum

bn = gum.fastBN("A->B")
bnmin, bnmax = gum.BayesNet(bn), gum.BayesNet(bn)
bnmin.cpt("A").fillWith([0.25, 0.5])
bnmax.cpt("A").fillWith([0.5, 0.75])
bnmin.cpt("B")[:] = [[0.125, 0.625], [0.5, 0.25]]
bnmax.cpt("B")[:] = [[0.375, 0.875], [0.75, 0.5]]
cn = gum.CredalNet(bnmin, bnmax)
cn.intervalToCredal()
cn.computeBinaryCPTMinMax()
ie = gum.CNLoopyPropagation(cn)
ie.makeInference()
ie.saveInference("marginals.txt")
print(open("marginals.res").read().strip())  # the extension is replaced by .res
# [RESULTATS]
# P(A | e) =
# 		0  [ 0.25, 0.5 ] | 1  [ 0.5, 0.75 ]
# P(B | e) =
# 		0  [ 0.3125, 0.65625 ] | 1  [ 0.34375, 0.6875 ]
