import pyagrum as gum

bn = gum.fastBN("A{no|yes}->B{low|high}")
cn = gum.CredalNet(bn, bn)
cn.setInterval("A", 0, [0.2, 0.6], [0.4, 0.8])
sorted(cn.srcCredalSets()[cn.idFromName("A")][0])
# [[0.2, 0.8], [0.4, 0.6]]

# credal set of B given A=yes, selected by the values of the parents
cn.setInterval("B", {"A": "yes"}, [0.1, 0.5], [0.5, 0.9])
cn.credalSetSpecification("B", {"A": "yes"}) == gum.CredalNet.CredalSetSpecification_Intervals
# True
