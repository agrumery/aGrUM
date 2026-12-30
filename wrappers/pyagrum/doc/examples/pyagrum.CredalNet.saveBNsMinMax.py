import pyagrum as gum

gum.initRandom(42)
bn = gum.fastBN("A->B")
counts = gum.BayesNet(bn)  # number of cases for each value of the parents
counts.cpt("A").fillWith(100)
counts.cpt("B")[:] = [[40, 40], [60, 60]]
cn = gum.CredalNet(bn, counts)
# saveBNsMinMax is deprecated after 3.5.1
cn.contaminate(0.8, False)
gum.saveBN(cn.minBN(), "min.bif")
gum.saveBN(cn.maxBN(), "max.bif")
bnmin, bnmax = gum.loadBN("min.bif"), gum.loadBN("max.bif")
all(lo <= up for lo, up in zip(bnmin.cpt("A").tolist(), bnmax.cpt("A").tolist()))
# True
