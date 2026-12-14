import pyagrum as gum

# a chain of 2400 binary variables with uniform factors, one variable out of two observed: P(e) = 2^-1200
n = 2400
mrf = gum.fastMRF(";".join(f"X{i}--X{i + 1}" for i in range(n - 1)))
for i in range(n - 1):
  mrf.factor({f"X{i}", f"X{i + 1}"}).fillWith(1)
ie = gum.ShaferShenoyMRFInference(mrf)
ie.setEvidence({f"X{i}": 0 for i in range(0, n, 2)})
ie.evidenceProbability()
# 0.0
round(ie.evidenceLog2Probability(), 6)
# -1200.0
