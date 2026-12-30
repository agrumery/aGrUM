# idmLearning is deprecated after 3.5.1: this example uses learnImpreciseDirichletModel
import pyagrum as gum

bn = gum.fastBN("A->B")
bn.cpt("A").fillWith([3, 7])  # counts of events
bn.cpt("B")[:] = [[1, 9], [5, 5]]
cn = gum.CredalNet(bn)
cn.learnImpreciseDirichletModel(2)
[[round(p, 4) for p in v] for v in cn.srcCredalSets()[bn.idFromName("A")][0]]
# [[0.4167, 0.5833], [0.25, 0.75]]
