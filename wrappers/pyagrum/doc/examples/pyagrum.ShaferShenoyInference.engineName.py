import pyagrum as gum

bn = gum.fastBN("A->B->C")
ie = gum.ShaferShenoyInference(bn)
ie.engineName()
# 'ShaferShenoyInference'
print(ie)  # str of an engine: its summary
# ShaferShenoyInference{nodes: 3, evidence: 0, targets: 3, joint targets: 0, state: outdated structure}
