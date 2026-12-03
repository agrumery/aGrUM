# requires: IPython, graphviz
import pyagrum as gum
import pyagrum.lib.notebook as gnb

cm = gum.CausalModel(gum.fastBN("W->X->Y;W->Y;Z->Y"))
html = gnb.getCausalImpactGraph(cm, on="Y", doing="X", knowing="Z", values={"X": "1", "Z": "0"})
