import pyagrum as gum

bn = gum.fastBN("A->B")
bn.cpt("A").fillWith([0.25, 0.75])
bn.cpt("B")[:] = [[0.5, 0.5], [0.1, 0.9]]
cn = gum.CredalNet(bn, gum.BayesNet(bn))
ie = gum.CNMonteCarloSampling(cn)
ie.setEvidence({"B": 1})
ie.makeInference()
print(ie.posteriorsToString())
# P(A=0|e) = [0.15625, 0.15625]
# P(A=1|e) = [0.84375, 0.84375]
# P(B=0|e) = [0, 0]
# P(B=1|e) = [1, 1]
