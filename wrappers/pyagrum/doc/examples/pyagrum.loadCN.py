import pyagrum as gum

gum.saveCN(gum.credalNetFromBN(gum.fastBN("A->B->C"), margin=0.05), "model.bgum")
cn = gum.loadCN("model.bgum")
cn.size()
# 3
