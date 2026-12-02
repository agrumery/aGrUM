import pyagrum as gum

v = gum.LabelizedVariable("smoking", "does the patient smoke ?", ["0", "1"])
v.toStringWithDescription()
# 'does the patient smoke ?{0|1}'
