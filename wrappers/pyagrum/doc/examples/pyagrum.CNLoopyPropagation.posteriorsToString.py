import pyagrum as gum

bn = gum.fastBN("A->B")
bn.cpt("A").fillWith([0.25, 0.75])
bn.cpt("B")[:] = [[0.5, 0.5], [0.25, 0.75]]
cn = gum.CredalNet(bn, gum.BayesNet(bn))
ie = gum.CNLoopyPropagation(cn)
ie.setEvidence({"A": 1})
ie.makeInference()
print(ie.posteriorsToString())
# P(A=0|e) = [0, 0]
# P(A=1|e) = [1, 1]
# P(B=0|e) = [0.25, 0.25]
# P(B=1|e) = [0.75, 0.75]
