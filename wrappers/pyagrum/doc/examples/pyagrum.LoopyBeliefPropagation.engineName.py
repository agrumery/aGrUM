import pyagrum as gum

bn = gum.fastBN("A->B->C")
ie = gum.LoopyBeliefPropagation(bn)
ie.engineName()
# 'LoopyBeliefPropagation'
print(ie)  # str of an engine: its summary
# LoopyBeliefPropagation{nodes: 3, evidence: 0, targets: 3, state: outdated structure}
