import pyagrum as gum

# D2 does not know D1, but a directed path goes from D1 to D2
diag = gum.fastID("*D1->X->$U<-*D2;D1->Y->D2")
ie = gum.ShaferShenoyLIMIDInference(diag)
ie.isSolvable()  # D2 is assumed to know D1 and Y
# True
ie.setImplicitNoForgetting(False)
ie.isSolvable()  # D2 only knows Y: the strategy found will be a local maximum
# False
