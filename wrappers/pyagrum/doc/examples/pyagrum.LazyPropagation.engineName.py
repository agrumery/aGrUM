import pyagrum as gum

bn = gum.fastBN("A->B->C")
ie = gum.LazyPropagation(bn)
ie.engineName()
# 'LazyPropagation'
print(ie)  # str of an engine: its summary
# LazyPropagation{nodes: 3, evidence: 0, targets: 3, joint targets: 0, state: outdated structure}
