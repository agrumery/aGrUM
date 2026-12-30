import pyagrum as gum

bn = gum.fastBN("A->B")
cn = gum.CredalNet(bn, bn)
ie = gum.CNLoopyPropagation(cn)
ie.setNumberOfThreads(3)
ie.getNumberOfThreads()
# 3
