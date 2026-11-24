import pyagrum as gum

dag = gum.fastDAG("A->B->C;D->C")
dag.ancestors("C")
# {0, 1, 3}
dag.ancestors(0)
# set()
