import pyagrum as gum

bn = gum.fastBN("A->B->C")
ie = gum.ShaferShenoyInference(bn)
print(ie.maxMemory())  # no limit by default
# 0.0
ie.setMaxMemory(0.5)
print(ie.maxMemory())
# 0.5
