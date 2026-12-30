import pyagrum as gum

bn = gum.fastBN("A[3]->B")
cn = gum.CredalNet(bn, bn)
cn.setVertices("A", 0, [[0.1, 0.2, 0.7], [0.3, 0.3, 0.4]])
ie = gum.CNGL2U(cn)
bcn = ie.binarizedCN()  # A is encoded by 2 bits, its control node A-c is binary (2 vertices)
sorted(bcn.names())
# ['A-b0', 'A-b1', 'A-c', 'B']
cn.size(), bcn.size()  # cn is not changed
# (2, 4)
