import pyagrum as gum

cn = gum.CredalNet()
a = cn.addVariable("A", 2)
cn.setVertices(a, 0, [[0.2, 0.8], [0.5, 0.5]])
cn.saveGUM("model.jgum")
cn2 = gum.CredalNet()
cn2.loadGUM("model.jgum")
cn2.srcCredalSets()[cn2.idFromName("A")]
# [[[0.2, 0.8], [0.5, 0.5]]]
