# fillConstraint is deprecated after 3.5.1: this example uses setInterval
import pyagrum as gum

bn = gum.fastBN("A->B")
cn = gum.CredalNet(bn, bn)
cn.setInterval(cn.srcBN().idFromName("A"), 0, [0.2, 0.6], [0.4, 0.8])
sorted(cn.srcCredalSets()[cn.srcBN().idFromName("A")][0])
# [[0.2, 0.8], [0.4, 0.6]]
