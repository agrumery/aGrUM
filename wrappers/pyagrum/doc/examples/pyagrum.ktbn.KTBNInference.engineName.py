import pyagrum as gum
import pyagrum.ktbn as ktbn

model = ktbn.KTBN.fromBN(gum.fastBN("X0->X1"))
ie = ktbn.KTBNInference(model)
ie.engineName()
# 'KTBNInference'
