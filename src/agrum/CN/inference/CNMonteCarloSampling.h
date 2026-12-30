/****************************************************************************
 *   This file is part of the aGrUM/pyAgrum library.                        *
 *                                                                          *
 *   Copyright (c) 2005-2026 by                                             *
 *       - Pierre-Henri WUILLEMIN(_at_LIP6)                                 *
 *       - Christophe GONZALES(_at_AMU)                                     *
 *                                                                          *
 *   The aGrUM/pyAgrum library is free software; you can redistribute it    *
 *   and/or modify it under the terms of either :                           *
 *                                                                          *
 *    - the GNU Lesser General Public License as published by               *
 *      the Free Software Foundation, either version 3 of the License,      *
 *      or (at your option) any later version,                              *
 *    - the MIT license (MIT),                                              *
 *    - or both in dual license, as here.                                   *
 *                                                                          *
 *   (see https://agrum.gitlab.io/articles/dual-licenses-lgplv3mit.html)    *
 *                                                                          *
 *   This aGrUM/pyAgrum library is distributed in the hope that it will be  *
 *   useful, but WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED,          *
 *   INCLUDING BUT NOT LIMITED TO THE WARRANTIES MERCHANTABILITY or FITNESS *
 *   FOR A PARTICULAR PURPOSE  AND NONINFRINGEMENT. IN NO EVENT SHALL THE   *
 *   AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER *
 *   LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE,        *
 *   ARISING FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR  *
 *   OTHER DEALINGS IN THE SOFTWARE.                                        *
 *                                                                          *
 *   See LICENCES for more details.                                         *
 *                                                                          *
 *   SPDX-FileCopyrightText: Copyright 2005-2026                            *
 *       - Pierre-Henri WUILLEMIN(_at_LIP6)                                 *
 *       - Christophe GONZALES(_at_AMU)                                     *
 *   SPDX-License-Identifier: LGPL-3.0-or-later OR MIT                      *
 *                                                                          *
 *   Contact  : info_at_agrum_dot_org                                       *
 *   homepage : http://agrum.gitlab.io                                      *
 *   gitlab   : https://gitlab.com/agrumery/agrum                           *
 *                                                                          *
 ****************************************************************************/


/**
 * @file
 * @brief Inference by basic sampling algorithm (pure random) of bnet in credal
 * networks.
 * @author Matthieu HOURBRACQ and Pierre-Henri WUILLEMIN(_at_LIP6) and Christophe GONZALES(_at_AMU)
 */

#ifndef GUM_CN_MONTE_CARLO_SAMPLING_H
#define GUM_CN_MONTE_CARLO_SAMPLING_H

#include <cmath>
#include <concepts>
#include <cstdint>
#include <limits>
#include <random>
#include <thread>

#include <agrum/CN/inference/multipleInferenceEngine.h>

namespace gum {
  namespace credal {

    /**
     * @brief An inference engine giving the binary logarithm of the probability of evidence
     * (an EvidenceInference: LazyPropagation, ShaferShenoyInference).
     */
    template < class ENGINE >
    concept GUM_EvidenceLog2Inference = requires(ENGINE& engine) {
      { engine.evidenceLog2Probability() } -> std::floating_point;
    };

    /**
     * @class CNMonteCarloSampling CNMonteCarloSampling.h
     *<agrum/CN/CNMonteCarloSampling.h>
     * @brief Inference by basic sampling algorithm (pure random) of bnet in
     *credal
     *networks.
     * @ingroup cn_group
     * @tparam GUM_SCALAR A floating type ( float, double, long double ... ).
     * @tparam BNInferenceEngine An inference engine of Bayes nets giving the probability of
     * evidence as a logarithm (GUM_EvidenceLog2Inference): LazyPropagation (recommended) or
     * ShaferShenoyInference.
     * @author Matthieu HOURBRACQ and Pierre-Henri WUILLEMIN(_at_LIP6)
     *
     * @warning a sampled Bayes net contributes to the vertices only if the evidence is possible
     * in it (P(e) > 0, tested once per sample); makeInference() raises IncompatibleEvidence if it
     * is impossible in every sampled Bayes net.
     */
    template < GUM_Numeric               GUM_SCALAR,
               GUM_EvidenceLog2Inference BNInferenceEngine = LazyPropagation< GUM_SCALAR > >
    class CNMonteCarloSampling: public MultipleInferenceEngine< GUM_SCALAR, BNInferenceEngine > {
      /** To easily acces MultipleInferenceEngine< GUM_SCALAR, BNInferenceEngine
       * >
       * methods. */
      using _infEs_ = MultipleInferenceEngine< GUM_SCALAR, BNInferenceEngine >;

      /// for each thread, whether one of its samples was compatible with the evidence (char, not
      /// bool: the threads write concurrently)
      std::vector< char > _compatible_sample_;

      /// @name Private initialization methods
      /// @{
      /** Initialize approximation Scheme. */
      void _mcInitApproximationScheme_();
      /** The smallest epsilon: below, a variation of the bounds is rounding. */
      static double _minimalEpsilon_();
      /** Initialize threads data. */
      void _mcThreadDataCopy_();
      /// @}

      /// @name Private algorithm methods
      /// @{
      /** Thread samples a IBayesNet from the CredalNet. */
      inline void _verticesSampling_(Size this_thread);

      /** Insert CredalNet evidence into a thread BNInferenceEngine. */
      inline void _insertEvidence_(Size this_thread);

      /** Thread performs an inference using BNInferenceEngine. Calls
       *  _verticesSampling_ and  _insertEvidence_. */
      inline void _threadInference_(Size this_thread);

      /** Update thread data after a IBayesNet inference. */
      inline void _threadUpdate_(Size this_thread);

      /**
       * Get the binary representation of a given value.
       * @param toFill A reference to the bits to fill. Size must be correct
       * before
       * passing argument (i.e. big enough to represent \c value)
       * @param value The constant integer we want to binarize.
       */
      inline void _binaryRep_(std::vector< bool >& toFill, const Idx value) const;

      /// @}

      protected:

      public:
      /// @name Constructors / Destructors
      /// @{
      /**
       * Constructor.
       * @param credalNet The CredalNet to be used by the algorithm.
       */
      explicit CNMonteCarloSampling(const CredalNet< GUM_SCALAR >& credalNet);
      /** Destructor. */
      ~CNMonteCarloSampling() override;

      /// returns "CNMonteCarloSampling", the name of this inference algorithm
      std::string engineName() const override;
      /// @}

      /// @name Public algorithm methods
      /// @{

      /**
       * @brief Starts the inference.
       * @throw IncompatibleEvidence if the evidence is impossible in every sampled Bayes net.
       * @throw InvalidArgument if repetitiveIndependence() and the network is not dynamic any more.
       */
      void makeInference() override;

      /// @}

      /**
       * @brief Set the threshold of the epsilon stopping criterion.
       *
       * The posteriors of a sample may differ by a few ulps from one thread to another: a variation
       * of the bounds below 1000 times the machine epsilon of GUM_SCALAR is rounding, not a new
       * vertex. A smaller threshold would make the number of samples, hence the result, depend on
       * the number of threads: it is refused.
       *
       * @param eps The new threshold (at least 1000 times the machine epsilon of GUM_SCALAR).
       * @throw OutOfBounds Raised if eps is below this floor.
       */
      void setEpsilon(double eps) override;

      /**
       * @brief Whether the time slices of a dynamic network share their tables (dynamic repetitive
       * extension) or not (dynamic strong extension, by default).
       *
       * A change of this option puts the results out of date. makeInference() raises
       * InvalidArgument if the network is not dynamic any more (see invalidateTensors()).
       *
       * @param flag \c true for the repetitive independence.
       * @throw InvalidArgument if flag is true and the network is not dynamic (nothing is changed).
       */
      void setRepetitiveIndependence(const bool flag);

      /// @return \c true if the time slices share their tables (see setRepetitiveIndependence)
      bool repetitiveIndependence() const;

      /// @deprecated deprecated after 3.5.1: use setRepetitiveIndependence
      [[deprecated("setRepetitiveInd is deprecated after 3.5.1, use setRepetitiveIndependence "
                   "instead")]] void
          setRepetitiveInd(const bool repetitive) override;

      /// @deprecated deprecated after 3.5.1: use repetitiveIndependence
      [[deprecated(
          "repetitiveInd is deprecated after 3.5.1, use repetitiveIndependence instead")]] bool
          repetitiveInd() const override;

      /// unsigned int notOptDelete;

      void insertEvidenceFile(std::string_view path) override;
    };


#ifndef GUM_NO_EXTERN_TEMPLATE_CLASS
    GUM_IGNORE_ATTRIBUTES_BEGIN
    extern template class GUM_PUBLIC_CN CNMonteCarloSampling< float, LazyPropagation< float > >;

    extern template class GUM_PUBLIC_CN CNMonteCarloSampling< double, LazyPropagation< double > >;
    GUM_IGNORE_ATTRIBUTES_END
#endif


  }   // namespace credal
}   // namespace gum

#include <agrum/CN/inference/CNMonteCarloSampling_tpl.h>

#endif
