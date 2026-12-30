import pyagrum as gum

bn = gum.fastBN("A->B->C")
ie = gum.LoopyWeightedSampling(bn)
ie.engineName()
# 'LoopyWeightedSampling'
print(ie)  # str of an engine: its summary
# LoopyWeightedSampling{nodes: 3, evidence: 0, targets: 3, state: outdated structure}
