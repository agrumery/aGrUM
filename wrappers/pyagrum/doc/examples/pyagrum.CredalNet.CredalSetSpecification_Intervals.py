import pyagrum as gum

bn = gum.fastBN("A{no|yes}->C{low|mid|high}")
cn = gum.CredalNet(bn, bn)  # one distribution per credal set
cn.setInterval("C", 0, [0.1, 0.2, 0.3], [0.5, 0.6, 0.7])
gum.CredalNet.CredalSetSpecification_Intervals
# 1
cn.credalSetSpecification("C", 0) == gum.CredalNet.CredalSetSpecification_Intervals
# True
