# epsilonMean is deprecated after 3.5.1: this example uses perturbationMean
import pyagrum as gum

gum.initRandom(42)
bn = gum.fastBN("A->B")
counts = gum.BayesNet(bn)  # number of cases for each value of the parents
counts.cpt("A").fillWith(100)
counts.cpt("B")[:] = [[40, 40], [60, 60]]
cn = gum.CredalNet(bn, counts)
cn.contaminate(0.8, False)
eps = cn.perturbationMean()
0 < eps < 1
# True
cn.perturbationMin() <= cn.perturbationMean() <= cn.perturbationMax()
# True
