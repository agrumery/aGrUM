import pyagrum as gum

mrf = gum.fastMRF("A--B;B--C")
ie = gum.ShaferShenoyMRFInference(mrf)
print(ie.maxMemory())  # no limit by default
# 0.0
ie.setMaxMemory(0.5)
print(ie.maxMemory())
# 0.5
