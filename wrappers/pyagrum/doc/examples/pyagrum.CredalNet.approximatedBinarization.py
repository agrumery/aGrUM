# approximatedBinarization is deprecated after 3.5.1 and does nothing: no inference needs a binarized credal net
import pyagrum as gum

bn = gum.fastBN("A[3]->B")
cn = gum.CredalNet.fromBNWithMargin(bn, 0.1)
ie = gum.CNLoopyPropagation(cn)  # works on the variables of cn
ie.makeInference()
ie.posteriorMin("A").variable(0).domainSize()
# 3
