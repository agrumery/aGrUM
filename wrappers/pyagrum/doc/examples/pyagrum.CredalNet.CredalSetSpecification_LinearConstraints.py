import pyagrum as gum

bn = gum.fastBN("A{no|yes}->C{low|mid|high}")
cn = gum.CredalNet(bn, bn)  # one distribution per credal set
cn.setLinearConstraints("C", 0, ["P(low) <= P(high)"])
gum.CredalNet.CredalSetSpecification_LinearConstraints
# 2
cn.credalSetSpecification("C", 0) == gum.CredalNet.CredalSetSpecification_LinearConstraints
# True
