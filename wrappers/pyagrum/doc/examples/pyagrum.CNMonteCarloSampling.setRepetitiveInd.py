import pyagrum as gum

gum.initRandom(42)
bn = gum.fastBN("A->B")
bnmin, bnmax = gum.BayesNet(bn), gum.BayesNet(bn)
bnmin.cpt("A").fillWith([0.2, 0.6])
bnmax.cpt("A").fillWith([0.4, 0.8])
bnmin.cpt("B")[:] = [[0.1, 0.7], [0.5, 0.3]]
bnmax.cpt("B")[:] = [[0.3, 0.9], [0.7, 0.5]]
cn = gum.CredalNet(bnmin, bnmax)
ie = gum.CNMonteCarloSampling(cn)
# setRepetitiveInd is deprecated after 3.5.1
ie.setRepetitiveIndependence(False)  # only useful for dynamic credal networks
ie.makeInference()
[round(p, 4) for p in ie.posteriorMin("A").tolist()]
# [0.2, 0.6]
