import pyagrum as gum

bn = gum.fastBN("A{no|yes}->C{low|mid|high}")
cn = gum.CredalNet(bn, bn)  # one distribution per credal set
cn.setLinearConstraints("C", 0, ["2 * P(low) <= P(mid)"])
cn.credalSetSpecification("C", 0) == gum.CredalNet.CredalSetSpecification_LinearConstraints
# True
cn.credalSetSpecification("C", 1) == gum.CredalNet.CredalSetSpecification_Intervals
# True
