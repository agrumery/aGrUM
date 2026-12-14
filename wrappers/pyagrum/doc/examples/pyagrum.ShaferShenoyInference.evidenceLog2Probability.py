import pyagrum as gum

# a chain of 2400 binary variables, one variable out of two observed: P(e) = 2^-1200
n = 2400
bn = gum.fastBN("->".join(f"X{i}" for i in range(n)))
bn.cpt("X0").fillWith([0.5, 0.5])
for i in range(1, n):
  bn.cpt(f"X{i}").fillWith([0.5, 0.5, 0.5, 0.5])
ie = gum.ShaferShenoyInference(bn)
ie.setEvidence({f"X{i}": 0 for i in range(0, n, 2)})
ie.evidenceProbability()
# 0.0
round(ie.evidenceLog2Probability(), 6)
# -1200.0
