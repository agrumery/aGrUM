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
ie.marginalMin("B").tolist(), ie.marginalMax("B").tolist()  # saveInference is deprecated after 3.5.0
# ([0.3125, 0.34375], [0.65625, 0.6875])
