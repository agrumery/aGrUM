# fillConstraints is deprecated after 3.5.1: this example uses setAllIntervals
import pyagrum as gum

bn = gum.fastBN("A->B")
cn = gum.CredalNet(bn, bn)
cn.setAllIntervals(cn.srcBN().idFromName("A"), [0.2, 0.6], [0.4, 0.8])
sorted(cn.srcCredalSets()[cn.srcBN().idFromName("A")][0])
# [[0.2, 0.8], [0.4, 0.6]]
