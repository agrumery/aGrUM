import pyagrum as gum

bn = gum.fastBN("A[3]->B")
cn = gum.CredalNet(bn, bn)
cn.setVertices("A", 0, [[0.1, 0.2, 0.7], [0.3, 0.3, 0.4]])
ie = gum.CNGL2U(cn)
ccn = ie.controlledCN()  # B is precise: no control node
sorted(ccn.names())
# ['A', 'A-c', 'B']
ccn.srcCredalSets()[ccn.idFromName("A-c")]  # any distribution over the 2 vertices of A
# [[[1.0, 0.0], [0.0, 1.0]]]
ccn.srcCredalSets()[ccn.idFromName("A")]  # a precise distribution for each state of A-c
# [[[0.1, 0.2, 0.7]], [[0.3, 0.3, 0.4]]]
