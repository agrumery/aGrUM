import pyagrum as gum

bn = gum.fastBN("A->B")
cn = gum.CredalNet(bn, bn)
ie = gum.CNMonteCarloSampling(cn)
ie.setNumberOfThreads(2)
ie.getNumberOfThreads()
# 2
ie.setNumberOfThreads(0)  # back to aGrUM's default number of threads
ie.isGumNumberOfThreadsOverriden()
# False
