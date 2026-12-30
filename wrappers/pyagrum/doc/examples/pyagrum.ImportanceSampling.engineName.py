import pyagrum as gum

bn = gum.fastBN("A->B->C")
ie = gum.ImportanceSampling(bn)
ie.engineName()
# 'ImportanceSampling'
print(ie)  # str of an engine: its summary
# ImportanceSampling{nodes: 3, evidence: 0, targets: 3, state: outdated structure}
