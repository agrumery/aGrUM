import pyagrum as gum

bn = gum.fastBN("A{no|yes}->C{low|mid|high}")
cn = gum.CredalNet(bn, bn)  # one distribution per credal set

# credal set of C given A=no: 2 P(low) <= P(mid) and P(mid) <= P(low) + P(high), i.e. A x <= b
cn.setLinearConstraints("C", 0, A=[[2, -1, 0], [-1, 1, -1]], b=[0, 0])

# credal set of C given A=yes: the equality P(low) + P(mid) = 2 P(high), written as text (or Aeq=[[1, 1, -2]], beq=[0])
cn.setLinearConstraints("C", 1, ["P(low) + P(mid) == 2 * P(high)"])

c = cn.idFromName("C")
sorted([round(p, 4) for p in vertex] for vertex in cn.srcCredalSets()[c][0])
# [[0.0, 0.0, 1.0], [0.0, 0.5, 0.5], [0.25, 0.5, 0.25]]
sorted([round(p, 4) for p in vertex] for vertex in cn.srcCredalSets()[c][1])
# [[0.0, 0.6667, 0.3333], [0.6667, 0.0, 0.3333]]
