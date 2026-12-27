# requires: pandas
from pyagrum.lib.discreteTypeProcessor import DiscreteTypeProcessor

processor = DiscreteTypeProcessor(discretizationThreshold=40)
processor.discretizationRatio = 0.5
processor.discretizationThreshold, processor.discretizationRatio
# (None, 0.5)
