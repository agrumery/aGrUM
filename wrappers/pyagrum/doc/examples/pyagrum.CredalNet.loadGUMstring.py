import pyagrum as gum

cn = gum.credalNetFromBN(gum.fastBN("A->B"), contamination=0.1)
s = cn.saveGUMstring()  # a JSON text
cn2 = gum.CredalNet()
cn2.loadGUMstring(s)
sorted(cn2.names())
# ['A', 'B']
cn2.srcCredalSets() == cn.srcCredalSets()
# True
