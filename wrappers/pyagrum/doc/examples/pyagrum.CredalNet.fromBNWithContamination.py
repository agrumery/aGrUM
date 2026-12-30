import pyagrum as gum

bn = gum.fastBN("A[3]->B")
bn.cpt("A").fillWith([0.2, 0.3, 0.5])
cn = gum.CredalNet.fromBNWithContamination(bn, 0.1)  # p becomes [0.9 p, 0.9 p + 0.1]
ie = gum.CNMonteCarloSampling(cn)
ie.makeInference()
[round(v, 3) for v in ie.posteriorMin("A").tolist()]
# [0.18, 0.27, 0.45]
[round(v, 3) for v in ie.posteriorMax("A").tolist()]
# [0.28, 0.37, 0.55]
