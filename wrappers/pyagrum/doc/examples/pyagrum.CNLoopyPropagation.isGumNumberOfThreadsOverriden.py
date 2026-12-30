import pyagrum as gum

bn = gum.fastBN("A->B")
cn = gum.CredalNet(bn, bn)
ie = gum.CNLoopyPropagation(cn)
ie.isGumNumberOfThreadsOverriden()
# False
ie.setNumberOfThreads(2)
ie.isGumNumberOfThreadsOverriden()
# True
