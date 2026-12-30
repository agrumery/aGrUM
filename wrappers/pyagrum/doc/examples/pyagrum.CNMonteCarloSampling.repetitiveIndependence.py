import pyagrum as gum

# a dynamic credal network: an imprecise transition of X between the time steps 0 and 1
bnmin = gum.fastBN("X_0{0|1}->X_1{0|1}")
bnmin.cpt("X_0").fillWith([0.4, 0.4])
bnmin.cpt("X_1")[:] = [[0.7, 0.1], [0.3, 0.5]]
bnmax = gum.BayesNet(bnmin)
bnmax.cpt("X_0").fillWith([0.6, 0.6])
bnmax.cpt("X_1")[:] = [[0.9, 0.3], [0.5, 0.7]]
cn = gum.CredalNet(bnmin, bnmax)
ie = gum.CNMonteCarloSampling(cn)
ie.repetitiveIndependence()
# False
ie.setRepetitiveIndependence(True)
ie.repetitiveIndependence()
# True
