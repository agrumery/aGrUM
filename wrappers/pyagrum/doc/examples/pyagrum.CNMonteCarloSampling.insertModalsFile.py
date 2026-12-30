import pyagrum as gum

gum.initRandom(42)
bn = gum.fastBN("A{0|10}->B")  # A takes the values 0 and 10
bnmin, bnmax = gum.BayesNet(bn), gum.BayesNet(bn)
bnmin.cpt("A").fillWith([0.2, 0.6])
bnmax.cpt("A").fillWith([0.4, 0.8])
bnmin.cpt("B")[:] = [[0.1, 0.7], [0.5, 0.3]]
bnmax.cpt("B")[:] = [[0.3, 0.9], [0.7, 0.5]]
cn = gum.CredalNet(bnmin, bnmax)
ie = gum.CNMonteCarloSampling(cn)
ie.makeInference()
round(ie.expectationMin("A"), 4), round(ie.expectationMax("A"), 4)  # insertModalsFile is deprecated after 3.5.1
# (6.0, 8.0)
