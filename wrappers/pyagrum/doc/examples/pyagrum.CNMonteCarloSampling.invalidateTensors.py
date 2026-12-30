import pyagrum as gum

bn = gum.fastBN("A->B")
bn.cpt("A").fillWith([0.3, 0.7])
bn.cpt("B").fillWith([0.9, 0.1, 0.3, 0.7])
cn = gum.credalNetFromBN(bn, margin=0.1)
ie = gum.CNMonteCarloSampling(cn)
ie.makeInference()
[round(p, 4) for p in ie.posteriorMax("A").tolist()]
# [0.4, 0.8]
cn.setInterval("A", 0, [0.5, 0.3], [0.7, 0.5])  # the inference is not notified
ie.invalidateTensors()
ie.makeInference()
[round(p, 4) for p in ie.posteriorMax("A").tolist()]
# [0.7, 0.5]
