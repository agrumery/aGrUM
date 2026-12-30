import pyagrum as gum

bn = gum.fastBN("A{no|yes}->C{low|mid|high}")
cn = gum.CredalNet(bn, bn)  # one distribution per credal set
cn.setLinearConstraints("C", 0, A=[[2, -1, 0], [-1, 1, -1], [-1, 0, 0], [1, 0, 0]], b=[0, 0, -0.1, 0.3])
cn.linearConstraintsToString("C", 0)
# ('2 * P(low) <= P(mid)', 'P(mid) <= P(low) + P(high)', '0.1 <= P(low) <= 0.3')
