import pyagrum as gum

diag = gum.fastID("*D1->X->$U<-*D2;D1->Y->D2")
ie = gum.ShaferShenoyLIMIDInference(diag)
ie.implicitNoForgetting()
# True
ie.setImplicitNoForgetting(False)
ie.implicitNoForgetting()
# False
