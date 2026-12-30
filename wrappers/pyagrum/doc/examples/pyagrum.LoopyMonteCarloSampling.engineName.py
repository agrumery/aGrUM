import pyagrum as gum

bn = gum.fastBN("A->B->C")
ie = gum.LoopyMonteCarloSampling(bn)
ie.engineName()
# 'LoopyMonteCarloSampling'
print(ie)  # str of an engine: its summary
# LoopyMonteCarloSampling{nodes: 3, evidence: 0, targets: 3, state: outdated structure}
