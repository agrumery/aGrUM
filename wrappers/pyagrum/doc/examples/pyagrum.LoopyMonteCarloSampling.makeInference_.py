import pyagrum as gum

bn = gum.fastBN("A->B<-C")
ie = gum.LoopyMonteCarloSampling(bn)
ie.makeInference_()  # deprecated: use makeInference() instead
round(ie.posterior("B").sum(), 4)
# 1.0
