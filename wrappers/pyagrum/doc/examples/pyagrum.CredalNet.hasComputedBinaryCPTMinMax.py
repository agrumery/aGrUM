import pyagrum as gum

bn = gum.fastBN("A->B")
bnmin, bnmax = gum.BayesNet(bn), gum.BayesNet(bn)
bnmin.cpt("A").fillWith([0.2, 0.6])
bnmax.cpt("A").fillWith([0.4, 0.8])
bnmin.cpt("B")[:] = [[0.1, 0.7], [0.5, 0.3]]
bnmax.cpt("B")[:] = [[0.3, 0.9], [0.7, 0.5]]
cn = gum.CredalNet(bnmin, bnmax)
ie = gum.CNLoopyPropagation(cn)
# hasComputedBinaryCPTMinMax is deprecated after 3.5.1: the inference computes the bounds itself
ie.makeInference()
[round(p, 4) for p in ie.posteriorMin("B").tolist()], [round(p, 4) for p in ie.posteriorMax("B").tolist()]
# ([0.34, 0.38], [0.62, 0.66])
