import pyagrum as gum

diag = gum.fastID("X->*D->$U<-X")
ie = gum.ShaferShenoyLIMIDInference(diag)
ie.engineName()
# 'ShaferShenoyLIMIDInference'
print(ie)  # str of an engine: its summary
# ShaferShenoyLIMIDInference{nodes: 3, evidence: 0, state: outdated structure}
