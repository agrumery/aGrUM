# NodeType_Indic is deprecated after 3.5.1: no network has indicator nodes any more
import pyagrum as gum

bn = gum.fastBN("A[3]->B")
cn = gum.CredalNet(bn, bn)
sorted(cn.nodeType(n) for n in cn.nodes())  # never NodeType_Indic
# [0, 0]
