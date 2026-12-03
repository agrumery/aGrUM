import pyagrum as gum

bn = gum.fastBN("W->X->Y;W->Y")
cm = gum.CausalModel(bn)
ci = gum.CausalImpact(cm, on="Y", doing="X")
ci.formulaNames()  # the adjustment set W is used by the formula
# ('W', 'X', 'Y')
