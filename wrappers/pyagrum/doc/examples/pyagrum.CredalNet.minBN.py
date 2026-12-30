import pyagrum as gum

cn = gum.CredalNet()
a = cn.addVariable("A", 2)
c = cn.addVariable("C", 3)
cn.addArc(a, c)
cn.setInterval(a, 0, [0.2, 0.6], [0.4, 0.8])  # a credal set given by intervals
cn.setVertices(c, 0, [[0.2, 0.3, 0.5], [0.4, 0.4, 0.2]])  # credal sets given by their vertices
cn.setVertices(c, 1, [[1.0, 0.0, 0.0]])
cn.minBN().cpt("A").tolist()  # the lower bounds of the intervals
# [0.2, 0.6]
cn.minBN().cpt("C").tolist()  # the minimum of each probability over the vertices
# [[0.2, 0.3, 0.2], [1.0, 0.0, 0.0]]
gum.saveBN(cn.minBN(), "min.bif")  # it can be saved as any Bayesian network
