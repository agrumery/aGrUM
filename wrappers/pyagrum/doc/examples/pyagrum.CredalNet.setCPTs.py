# setCPTs is deprecated after 3.5.1: this example uses setAllVertices
import pyagrum as gum

cn = gum.CredalNet()
a = cn.addVariable("A", 2)
b = cn.addVariable("B", 2)
cn.addArc(a, b)
cn.setAllVertices(a, [[[0.2, 0.8], [0.6, 0.4]]])  # 1 credal set with 2 vertices
cn.setAllVertices(b, [[[0.1, 0.9]], [[0.3, 0.7], [0.5, 0.5]]])  # 1 credal set for each value of A
cn.srcCredalSets()[b]
# [[[0.1, 0.9]], [[0.3, 0.7], [0.5, 0.5]]]
