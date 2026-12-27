# requires: pandas
from pyagrum.lib.discreteTypeProcessor import DiscreteTypeProcessor

processor = DiscreteTypeProcessor(discretizationRatio=0.5)
processor.discretizationThreshold = 40
processor.discretizationThreshold, processor.discretizationRatio
# (40, None)
