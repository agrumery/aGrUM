# -*- coding: utf-8 -*-

#(c) Copyright 2011-2024 by Pierre-Henri Wuillemin(@LIP6)  (pierre-henri.wuillemin@lip6.fr)

#Permission to use, copy, modify, and distribute this
#software and its documentation for any purpose and
#without fee or royalty is hereby granted, provided
#that the above copyright notice appear in all copies
#and that both that copyright notice and this permission
#notice appear in supporting documentation or portions
#thereof, including modifications, that you make.

#THE AUTHOR P.H. WUILLEMIN (@LIP6)  DISCLAIMS ALL WARRANTIES
#WITH REGARD TO THIS SOFTWARE, INCLUDING ALL IMPLIED
#WARRANTIES OF MERCHANTABILITY AND FITNESS, IN NO EVENT
#SHALL THE AUTHOR BE LIABLE FOR ANY SPECIAL, INDIRECT
#OR CONSEQUENTIAL DAMAGES OR ANY DAMAGES WHATSOEVER
#RESULTING FROM LOSS OF USE, DATA OR PROFITS, WHETHER
#IN AN ACTION OF CONTRACT, NEGLIGENCE OR OTHER TORTIOUS
#ACTION, ARISING OUT OF OR IN CONNECTION WITH THE USE
#OR PERFORMANCE OF THIS SOFTWARE!

"""
see http://www.ncbi.nlm.nih.gov/pubmed/1762578
or
http://www.cs.cmu.edu/afs/cs/project/jair/pub/volume10/jaakkola99a-html/node2.html

The real QMR-DT model is copyright, but we can create a random QMR-like model as follows.
"""

import pyagrum as gum
import random

def create_qmr(nD,nF,density):
    """
    create qmr BN using

    nD = number of disease
    nF = number of findings
    density = proba for disease i to be linked to finding j
    """
    name="qmr%d-%d-%f"%(nD,nF,density)
    bn=gum.BayesNet(name)

    lDis=[bn.add(gum.RangeVariable("D%4d"%i,"D%4d"%i,2)) for i in range(nD)]

    # add noisyOR nodes with random leaks
    leaks=[random.uniform(0.1,0.9) for _ in range(nF)]
    lFind=[bn.addNoisyOR(gum.RangeVariable("F%d"%i,"F%d"%i,2),leaks[i]) for i in range(nF)]

    for node in lDis:
        prior=random.uniform(0.01,0.99)
        bn.cpt(node)[:]=[prior,1-prior]

    for i in lDis:
        for j,leak in zip(lFind,leaks):
            if random.random()<density:
                # add new cause i to noisyOR j with random weight (at least the leak)
                bn.addWeightedArc(i,j,random.uniform(leak,0.95))
    return bn

if __name__=="__main__":
    import pyagrum.lib.image as image
    print("building qmr")
    bn=create_qmr(60,60,0.1)
    print("generating pdf")
    image.export(bn,bn.property('name')+".pdf")
