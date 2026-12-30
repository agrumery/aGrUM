import pyagrum as gum

cn = gum.credalNetFromBN(gum.fastBN("A->B"), margin=0.1)
cn.saveGUM("model.jgum")  # text, the format given by the extension
cn.saveGUM("model.bgum")  # binary
cn2 = gum.CredalNet()
cn2.loadGUM("model.bgum")
cn2.srcCredalSets() == cn.srcCredalSets()
# True
