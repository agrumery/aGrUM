import pyagrum as gum

bn = gum.fastBN("A->B->C")
ie = gum.LoopyImportanceSampling(bn)
ie.engineName()
# 'LoopyImportanceSampling'
print(ie)  # str of an engine: its summary
# LoopyImportanceSampling{nodes: 3, evidence: 0, targets: 3, state: outdated structure}
