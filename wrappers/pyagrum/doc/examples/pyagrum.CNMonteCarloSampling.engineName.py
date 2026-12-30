import pyagrum as gum

bn = gum.fastBN("A->B")
bn.cpt("A").fillWith([0.25, 0.75])
bn.cpt("B")[:] = [[0.5, 0.5], [0.1, 0.9]]
cn = gum.CredalNet(bn, gum.BayesNet(bn))
ie = gum.CNMonteCarloSampling(cn)
ie.engineName()
# 'CNMonteCarloSampling'
print(ie)  # str of an engine: its summary
# CNMonteCarloSampling{nodes: 2, evidence: 0, queries: 0, results: out of date}
