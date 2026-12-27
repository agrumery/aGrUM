import pyagrum as gum

gum.config.push()
gum.config.reset()
print("\n".join(gum.config.toString().splitlines()[:3]))  # same as print(gum.config)
# [core]                                  [tensor]                                 decisionArcStyle = tapered, bold, dotted
#   maxNumberOfThreads = -1                 maxRowsConsole = 6                     utilityArcStyle = dashed
#   randomSeed = 0                          columnWidthConsole = 9                 graphInferenceSize = 6
gum.config.pop()
