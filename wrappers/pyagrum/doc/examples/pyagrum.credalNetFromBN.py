import pyagrum as gum

bn = gum.fastBN("A[3]->B")
bn.cpt("A").fillWith([0.2, 0.3, 0.5])

# each probability p becomes [p - 0.1, p + 0.1] (clipped to [0, 1])
cn = gum.credalNetFromBN(bn, margin=0.1)
ie = gum.CNMonteCarloSampling(cn)
ie.makeInference()
[(round(lo, 3), round(hi, 3)) for lo, hi in zip(*(t.tolist() for t in ie.posteriorBounds("A")))]
# [(0.1, 0.3), (0.2, 0.4), (0.4, 0.6)]

# the Bayes net is wrong with probability 0.1: p becomes [0.9 p, 0.9 p + 0.1]
cn = gum.credalNetFromBN(bn, contamination=0.1)
ie = gum.CNMonteCarloSampling(cn)
ie.makeInference()
[(round(lo, 3), round(hi, 3)) for lo, hi in zip(*(t.tolist() for t in ie.posteriorBounds("A")))]
# [(0.18, 0.28), (0.27, 0.37), (0.45, 0.55)]
