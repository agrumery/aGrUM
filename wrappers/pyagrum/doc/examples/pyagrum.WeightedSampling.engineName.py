import pyagrum as gum

bn = gum.fastBN("A->B->C")
ie = gum.WeightedSampling(bn)
ie.engineName()
# 'WeightedSampling'
print(ie)  # str of an engine: its summary
# WeightedSampling{nodes: 3, evidence: 0, targets: 3, state: outdated structure}
