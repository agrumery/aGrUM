import pyagrum as gum

bn = gum.fastBN("A->B->C")
bn2 = bn.contextualize(observations={"A": 1}, interventions={"C": 0})  # deprecated: use pyagrum.mutilateBN
bn2.arcs()
# set()
bool((bn2.cpt("B")[:] == bn.cpt("B")[{"A": 1}]).all())  # P(B | A=1)
# True
bn2.cpt("C").tolist()
# [1.0, 0.0]
