import pyagrum as gum

bn = gum.fastBN("A[3]->B")
cn = gum.CredalNet.fromBNWithMargin(bn, 0.1)
ie = gum.CNGL2U(cn)
ie.addEvidence("A", 2)  # set on the bits of A: A-b0 = 0, A-b1 = 1
ie.makeInference()
lo, hi = ie.bitPosterior("A", 1)
lo.variable(0).name(), lo.tolist(), hi.tolist()
# ('A-b1', [0.0, 1.0], [0.0, 1.0])
