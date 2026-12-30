import pyagrum as gum

cn = gum.credalNetFromBN(gum.fastBN("A->B"), margin=0.1)
gum.saveCN(cn, "model.jgum")  # the format is given by the extension
gum.saveCN(cn, "model.pkl")
gum.loadCN("model.pkl").srcCredalSets() == gum.loadCN("model.jgum").srcCredalSets()
# True
