import pyagrum as gum

mrf = gum.fastMRF("A--B;B--C")
ie = gum.ShaferShenoyMRFInference(mrf)
ie.engineName()
# 'ShaferShenoyMRFInference'
print(ie)  # str of an engine: its summary
# ShaferShenoyMRFInference{nodes: 3, evidence: 0, targets: 3, joint targets: 0, state: outdated structure}
