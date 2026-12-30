import pyagrum as gum

bn = gum.fastBN("A{no|yes}->C{low|mid|high}")
cn = gum.CredalNet(bn, bn)  # one distribution per credal set
cn.setLinearConstraints("C", 0, ["2 * P(low) <= P(mid)", "P(low) + P(mid) == 2 * P(high)"])
cn.linearConstraints("C", 0)  # (A, b, Aeq, beq)
# ([[2.0, -1.0, 0.0]], [0.0], [[1.0, 1.0, -2.0]], [0.0])
