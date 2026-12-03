import pyagrum as gum

gum.config.push()
gum.config.reset()
print("\n".join(gum.config.toString().splitlines()[:3]))  # same as print(gum.config)
# [core]                                    columnWidthConsole = 9                       utilityVisibleDigits = 2
#   maxNumberOfThreads = -1                 visibleDigits = 4                            utilityShowStdev = True
#   randomSeed = 0                          withColors = True                            utilityShowLoss = False
gum.config.pop()
