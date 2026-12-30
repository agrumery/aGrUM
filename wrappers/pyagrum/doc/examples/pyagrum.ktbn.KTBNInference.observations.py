import pyagrum as gum
import pyagrum.ktbn as ktbn

model = ktbn.KTBN.fromBN(gum.fastBN("X0->X1"))
model.cpt("X", 0).fillWith([0.5, 0.5])
model.cpt("X", 1).fillWith([0.9, 0.1, 0.2, 0.8])  # P(X[t] | X[t-1])
ie = ktbn.KTBNInference(model)
ie.addObservation("X", 2, 1)
ie.addObservation("X", 0, [0.2, 0.6])
ie.observations()
# {'X[0]': [0.2, 0.6], 'X[2]': [0.0, 1.0]}
