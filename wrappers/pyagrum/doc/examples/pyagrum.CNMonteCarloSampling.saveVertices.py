import os
import tempfile

import pyagrum as gum

gum.initRandom(42)
bn = gum.fastBN("A->B")
bnmin, bnmax = gum.BayesNet(bn), gum.BayesNet(bn)
bnmin.cpt("A").fillWith([0.2, 0.6])
bnmax.cpt("A").fillWith([0.4, 0.8])
bnmin.cpt("B")[:] = [[0.1, 0.7], [0.5, 0.3]]
bnmax.cpt("B")[:] = [[0.3, 0.9], [0.7, 0.5]]
cn = gum.CredalNet(bnmin, bnmax)
ie = gum.CNMonteCarloSampling(cn)
ie.storeVertices(True)
ie.makeInference()
with tempfile.TemporaryDirectory() as tmp:
  path = os.path.join(tmp, "vertices.txt")
  ie.saveVertices(path)
  with open(path) as f:
    lines = f.read().split()
"A" in lines
# True
