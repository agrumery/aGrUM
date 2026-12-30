import pyagrum as gum

bn = gum.fastBN("A->B->C")
ie = gum.MonteCarloSampling(bn)
ie.engineName()
# 'MonteCarloSampling'
print(ie)  # str of an engine: its summary
# MonteCarloSampling{nodes: 3, evidence: 0, targets: 3, state: outdated structure}
