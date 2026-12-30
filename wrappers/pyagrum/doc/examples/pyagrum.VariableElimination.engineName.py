import pyagrum as gum

bn = gum.fastBN("A->B->C")
ie = gum.VariableElimination(bn)
ie.engineName()
# 'VariableElimination'
print(ie)  # str of an engine: its summary
# VariableElimination{nodes: 3, evidence: 0, targets: 3, joint targets: 0, state: outdated structure}
