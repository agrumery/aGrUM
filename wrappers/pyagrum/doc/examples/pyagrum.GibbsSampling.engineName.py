import pyagrum as gum

bn = gum.fastBN("A->B->C")
ie = gum.GibbsSampling(bn)
ie.engineName()
# 'GibbsSampling'
print(ie)  # str of an engine: its summary
# GibbsSampling{nodes: 3, evidence: 0, targets: 3, state: outdated structure}
