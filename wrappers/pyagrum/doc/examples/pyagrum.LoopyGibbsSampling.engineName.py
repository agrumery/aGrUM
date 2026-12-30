import pyagrum as gum

bn = gum.fastBN("A->B->C")
ie = gum.LoopyGibbsSampling(bn)
ie.engineName()
# 'LoopyGibbsSampling'
print(ie)  # str of an engine: its summary
# LoopyGibbsSampling{nodes: 3, evidence: 0, targets: 3, state: outdated structure}
