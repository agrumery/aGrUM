import pyagrum as gum

bn = gum.fastBN("A{no|yes}->C{low|mid|high}")
cn = gum.CredalNet(bn, bn)  # one distribution per credal set
cn.setVertices("C", 0, [[0.2, 0.3, 0.5], [0.4, 0.4, 0.2]])
gum.CredalNet.CredalSetSpecification_Vertices
# 0
cn.credalSetSpecification("C", 0) == gum.CredalNet.CredalSetSpecification_Vertices
# True
