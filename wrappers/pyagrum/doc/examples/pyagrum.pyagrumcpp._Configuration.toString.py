import pyagrum as gum

gum.config.push()
gum.config.reset()
print("\n".join(gum.config.toString().splitlines()[:3]))  # same as print(gum.config)
# [core]                                  [tensor]                                 utilityShape = hexagon
#   maxNumberOfThreads = -1                 maxRowsConsole = 6                     decisionShape = box
#   randomSeed = 0                          columnWidthConsole = 9                 decisionArcStyle = tapered, bold, dotted
gum.config.pop()
