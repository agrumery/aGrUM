import pyagrum as gum

bn = gum.fastBN("A")
bnmin, bnmax = gum.BayesNet(bn), gum.BayesNet(bn)
bnmin.cpt("A").fillWith([0.2, 0.6])
bnmax.cpt("A").fillWith([0.4, 0.8])
cn = gum.CredalNet(bnmin, bnmax)
print(cn.saveGUMstring(indent=-1))  # a credal set given by its intervals
# {"type":"CN","GumJsonVersion":"1.1","nodes":["A[2]"],"parents":{"A":[]},"credalSets":{"A":[{"min":[0.2,0.6],"max":[0.4,0.8]}]},"properties":{"name":"anonymousBN"}}
