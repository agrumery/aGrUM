import pyagrum as gum

p = gum.fastBN("A->B")
q = gum.fastBN("A->B")
dist = gum.GibbsBNdistance(p, q)
dist.setBurnIn(100)
dist.initApproximationScheme()
dist.remainingBurnIn()  # deprecated: the burn-in is done before the first iteration
# 0
