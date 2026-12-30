import pyagrum as gum

bn = gum.fastBN("A[3]->B")
bn.cpt("A").fillWith([0.2, 0.3, 0.5])
cn = gum.CredalNet.fromBNWithMargin(bn, 0.1)  # p becomes [p - 0.1, p + 0.1]
ie = gum.CNMonteCarloSampling(cn)
ie.makeInference()
[round(v, 3) for v in ie.posteriorMin("A").tolist()]
# [0.1, 0.2, 0.4]
[round(v, 3) for v in ie.posteriorMax("A").tolist()]
# [0.3, 0.4, 0.6]
