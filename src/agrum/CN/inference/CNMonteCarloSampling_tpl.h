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

#pragma once


#include <algorithm>

#include <agrum/base/core/configuration/configuration.h>
#include <agrum/base/core/exceptions.h>
#include <agrum/CN/inference/CNMonteCarloSampling.h>

namespace gum::credal {

  template < GUM_Numeric GUM_SCALAR, GUM_EvidenceLog2Inference BNInferenceEngine >
  CNMonteCarloSampling< GUM_SCALAR, BNInferenceEngine >::CNMonteCarloSampling(
      const CredalNet< GUM_SCALAR >& credalNet) :
      MultipleInferenceEngine< GUM_SCALAR, BNInferenceEngine >::MultipleInferenceEngine(credalNet) {
    _infEs_::repetitiveInd_ = false;
    _infEs_::storeVertices_ = false;
    _infEs_::storeBNOpt_    = false;

    // the time limit (enabled) and the period size come from the configuration
    const auto& conf = Configuration::instance();
    this->setMaxTime(conf.typed< double >("CNMontecarlo", "maxTime"));
    this->setPeriodSize(this->sizeFromConfiguration_("CNMontecarlo", "periodSize"));

    // default criteria (the user may change them): the sampling stops when a period finds no new
    // vertex (the variations below the floor are rounding), or on the time limit
    setEpsilon(_minimalEpsilon_());   // and enables the criterion
    this->disableMinEpsilonRate();
    this->disableMaxIter();

    GUM_CONSTRUCTOR(CNMonteCarloSampling)
  }

  template < GUM_Numeric GUM_SCALAR, GUM_EvidenceLog2Inference BNInferenceEngine >
  std::string CNMonteCarloSampling< GUM_SCALAR, BNInferenceEngine >::engineName() const {
    return "CNMonteCarloSampling";
  }

  template < GUM_Numeric GUM_SCALAR, GUM_EvidenceLog2Inference BNInferenceEngine >
  CNMonteCarloSampling< GUM_SCALAR, BNInferenceEngine >::~CNMonteCarloSampling() {
    GUM_DESTRUCTOR(CNMonteCarloSampling)
  }

  template < GUM_Numeric GUM_SCALAR, GUM_EvidenceLog2Inference BNInferenceEngine >
  void CNMonteCarloSampling< GUM_SCALAR, BNInferenceEngine >::setRepetitiveIndependence(
      const bool flag) {
    if (flag == _infEs_::repetitiveInd_) return;
    if (flag) this->repetitiveInit_();   // raises if the network is not dynamic
    _infEs_::repetitiveInd_ = flag;
    this->resultsUpToDate_  = false;
  }

  template < GUM_Numeric GUM_SCALAR, GUM_EvidenceLog2Inference BNInferenceEngine >
  bool CNMonteCarloSampling< GUM_SCALAR, BNInferenceEngine >::repetitiveIndependence() const {
    return _infEs_::repetitiveInd_;
  }

  template < GUM_Numeric GUM_SCALAR, GUM_EvidenceLog2Inference BNInferenceEngine >
  void CNMonteCarloSampling< GUM_SCALAR, BNInferenceEngine >::setRepetitiveInd(
      const bool repetitive) {
    setRepetitiveIndependence(repetitive);
  }

  template < GUM_Numeric GUM_SCALAR, GUM_EvidenceLog2Inference BNInferenceEngine >
  bool CNMonteCarloSampling< GUM_SCALAR, BNInferenceEngine >::repetitiveInd() const {
    return repetitiveIndependence();
  }

  template < GUM_Numeric GUM_SCALAR, GUM_EvidenceLog2Inference BNInferenceEngine >
  void CNMonteCarloSampling< GUM_SCALAR, BNInferenceEngine >::makeInference() {
    // the vertices are computed on demand: here, before the threads read them
    this->credalNet_->checkCredalSets();
    if (this->credalNetChanged_) this->readCredalNet_();
    // out-of-date results (another evidence) are forgotten; up-to-date ones get the new samples
    if (!this->resultsUpToDate_) this->resetResults_();
    if (_infEs_::repetitiveInd_) this->repetitiveInit_();
    _mcInitApproximationScheme_();
    _mcThreadDataCopy_();
    _compatible_sample_.assign(this->l_inferenceEngine_.size(), 0);

    // at least one period is sampled, whatever the stopping criteria
    GUM_SCALAR eps;

    auto psize = this->periodSize();

    // compute the number of threads to use
    const Size nb_threads = ThreadExecutor::nbRunningThreadsExecutors() == 0
                              ? this->getNumberOfThreads()
                              : 1;   // no nested multithreading

    // dispatch {0,...,psize} among the threads
    const auto ranges = gum::dispatchRangeToThreads(0, psize, (unsigned int)(nb_threads));

    // each sample draws with a generator seeded by (seed of the inference, index of the sample):
    // the samples, hence the result, do not depend on the number of threads
    const auto seed        = currentRandomGeneratorValue();
    Size       firstSample = 0;   // index of the first sample of the current period

    // create the function to be executed by the threads
    auto threadedExec = [this, ranges, seed, &firstSample](const std::size_t this_thread,
                                                           const std::size_t nb_threads) {
      auto&       generator  = this->generators_[this_thread];
      const auto& this_range = ranges[this_thread];
      for (Idx j = this_range.first; j < this_range.second; ++j) {
        const auto    sample = static_cast< std::uint64_t >(firstSample + j);
        std::seed_seq sequence{seed,
                               static_cast< unsigned int >(sample & 0xFFFFFFFFu),
                               static_cast< unsigned int >(sample >> 32)};
        generator.seed(sequence);
        _threadInference_(this_thread);
        _threadUpdate_(this_thread);
      }
    };

    do {
      eps = 0;

      // launch the threads
      ThreadExecutor::execute(nb_threads, threadedExec);
      firstSample += psize;

      this->updateApproximationScheme(int(psize));

      this->updateMarginals_();        // fusion threads + update margi

      eps = this->computeEpsilon_();   // also updates oldMargi

    } while (this->continueApproximationScheme(eps));

    if (std::ranges::none_of(_compatible_sample_, [](const char c) { return c != 0; })) {
      GUM_ERROR(IncompatibleEvidence, "The evidence is impossible in every sampled Bayes net")
    }

    if (_infEs_::storeVertices_) { this->verticesFusion_(); }

    if (!this->expectationMin_.empty()) { this->expFusion_(); }

    if (_infEs_::storeBNOpt_) { this->optFusion_(); }

    if (!this->expectationMin_.empty()) {
      this->dynamicExpectations_();   // work with any network
    }
    this->resultsUpToDate_ = true;
  }

  template < GUM_Numeric GUM_SCALAR, GUM_EvidenceLog2Inference BNInferenceEngine >
  void CNMonteCarloSampling< GUM_SCALAR, BNInferenceEngine >::_threadUpdate_(Size tId) {
    // a compatible evidence may have a probability below the smallest GUM_SCALAR: its logarithm
    // is finite
    if (std::isfinite(this->l_inferenceEngine_[tId]->evidenceLog2Probability())) {
      _compatible_sample_[tId] = 1;
      const DAG& tDag          = this->workingSet_[tId]->dag();

      for (auto node: tDag) {
        const Tensor< GUM_SCALAR >& tensor(this->l_inferenceEngine_[tId]->posterior(node));
        Instantiation               ins(tensor);
        std::vector< GUM_SCALAR >   vertex;

        for (ins.setFirst(); !ins.end(); ++ins) {
          vertex.push_back(tensor[ins]);
        }

        // true for redundancy elimination of node it credal set but since global
        // marginals are only updated at the end of each period of
        // approximationScheme, it is "useless" ( and expensive ) to check now
        this->updateThread_(tId, node, vertex, false);
      }
    }
  }

  template < GUM_Numeric GUM_SCALAR, GUM_EvidenceLog2Inference BNInferenceEngine >
  void CNMonteCarloSampling< GUM_SCALAR, BNInferenceEngine >::_threadInference_(Size tId) {
    _verticesSampling_(tId);

    // the CPTs of the working BN were changed in place (the evidence, inserted once per thread, is
    // kept)
    this->l_inferenceEngine_[tId]->invalidateTensors();
    this->l_inferenceEngine_[tId]->makeInference();
  }

  template < GUM_Numeric GUM_SCALAR, GUM_EvidenceLog2Inference BNInferenceEngine >
  void CNMonteCarloSampling< GUM_SCALAR, BNInferenceEngine >::_mcInitApproximationScheme_() {
    // the criteria are the user's ones (defaults set by the constructor)
    this->initApproximationScheme();
  }

  template < GUM_Numeric GUM_SCALAR, GUM_EvidenceLog2Inference BNInferenceEngine >
  double CNMonteCarloSampling< GUM_SCALAR, BNInferenceEngine >::_minimalEpsilon_() {
    // the posteriors of a sample may differ by a few ulps from one thread (inference engine) to
    // another: a variation of the bounds below this tolerance is rounding, not a new vertex (with a
    // threshold of 0, the number of samples, hence the result, depended on the number of threads)
    return 1000 * static_cast< double >(std::numeric_limits< GUM_SCALAR >::epsilon());
  }

  template < GUM_Numeric GUM_SCALAR, GUM_EvidenceLog2Inference BNInferenceEngine >
  void CNMonteCarloSampling< GUM_SCALAR, BNInferenceEngine >::setEpsilon(double eps) {
    if (eps < _minimalEpsilon_()) {
      GUM_ERROR(OutOfBounds,
                "The epsilon of CNMonteCarloSampling must be at least "
                    << _minimalEpsilon_()
                    << " (below, the result would depend on the number of threads)")
    }
    _infEs_::setEpsilon(eps);
  }

  template < GUM_Numeric GUM_SCALAR, GUM_EvidenceLog2Inference BNInferenceEngine >
  void CNMonteCarloSampling< GUM_SCALAR, BNInferenceEngine >::_mcThreadDataCopy_() {
    auto num_threads = this->getNumberOfThreads();
    this->initThreadsData_(num_threads, _infEs_::storeVertices_, _infEs_::storeBNOpt_);
    this->l_inferenceEngine_.resize(num_threads, nullptr);

    // create the BNs: do this in a single thread because Bayes Nets do not
    // support slaves in multi threading
    for (auto& thread_bn: this->workingSet_)
      thread_bn = new BayesNet< GUM_SCALAR >(this->credalNet_->srcBN());

    // create the function to be executed by the threads
    auto threadedExec = [this](const std::size_t this_thread, const std::size_t nb_threads) {
      this->l_marginalMin_[this_thread]    = this->marginalMin_;
      this->l_marginalMax_[this_thread]    = this->marginalMax_;
      this->l_expectationMin_[this_thread] = this->expectationMin_;
      this->l_expectationMax_[this_thread] = this->expectationMax_;

      _infEs_::l_clusters_[this_thread].resize(2);
      _infEs_::l_clusters_[this_thread][0] = _infEs_::t0_;
      _infEs_::l_clusters_[this_thread][1] = _infEs_::t1_;

      if (_infEs_::storeVertices_) { this->l_marginalSets_[this_thread] = this->marginalSets_; }

      this->workingSetE_[this_thread] = new List< const Tensor< GUM_SCALAR >* >();

      auto inference_engine = new BNInferenceEngine(this->workingSet_[this_thread]);
      inference_engine->setNumberOfThreads(1);

      this->l_inferenceEngine_[this_thread] = inference_engine;
      _insertEvidence_(this_thread);

      if (_infEs_::storeBNOpt_) {
        this->l_optimalNet_[this_thread] = new VarMod2BNsMap< GUM_SCALAR >(*this->credalNet_);
      }
    };

    // launch the threads
    ThreadExecutor::execute(num_threads, threadedExec);
  }

  template < GUM_Numeric GUM_SCALAR, GUM_EvidenceLog2Inference BNInferenceEngine >
  void CNMonteCarloSampling< GUM_SCALAR, BNInferenceEngine >::_binaryRep_(
      std::vector< bool >& toFill,
      const Idx            value) const {
    Idx  n      = value;
    auto tfsize = toFill.size();

    // get bits of choosen_vertex
    for (decltype(tfsize) i = 0; i < tfsize; i++) {
      toFill[i] = n & 1;
      n /= 2;
    }
  }

  template < GUM_Numeric GUM_SCALAR, GUM_EvidenceLog2Inference BNInferenceEngine >
  void CNMonteCarloSampling< GUM_SCALAR, BNInferenceEngine >::_verticesSampling_(Size this_thread) {
    IBayesNet< GUM_SCALAR >* working_bn       = this->workingSet_[this_thread];
    auto&                    random_generator = this->generators_[this_thread];
    const auto               cpt              = &this->credalNet_->srcCredalSets();

    using dBN = std::vector< std::vector< std::vector< bool > > >;

    dBN sample;

    if (_infEs_::storeBNOpt_) { sample = dBN(this->l_optimalNet_[this_thread]->getSampleDef()); }
    const auto sampleOf = [&](NodeId node) -> auto& {
      return sample[this->l_optimalNet_[this_thread]->position(node)];
    };

    if (_infEs_::repetitiveInd_) {
      const auto& t0 = _infEs_::l_clusters_[this_thread][0];
      const auto& t1 = _infEs_::l_clusters_[this_thread][1];

      for (const auto& elt: t0) {
        auto                  dSize = working_bn->variable(elt.first).domainSize();
        Tensor< GUM_SCALAR >* tensor(
            const_cast< Tensor< GUM_SCALAR >* >(&working_bn->cpt(elt.first)));
        std::vector< GUM_SCALAR > var_cpt(tensor->domainSize());

        Size pconfs = Size((*cpt)[elt.first].size());

        for (Size pconf = 0; pconf < pconfs; pconf++) {
          Size choosen_vertex = randomValue(random_generator, (*cpt)[elt.first][pconf].size());

          if (_infEs_::storeBNOpt_) { _binaryRep_(sampleOf(elt.first)[pconf], choosen_vertex); }

          for (Size mod = 0; mod < dSize; mod++) {
            var_cpt[pconf * dSize + mod] = (*cpt)[elt.first][pconf][choosen_vertex][mod];
          }
        }   // end of : pconf

        tensor->fillWith(var_cpt);

        Size t0esize = Size(elt.second.size());

        for (Size pos = 0; pos < t0esize; pos++) {
          if (_infEs_::storeBNOpt_) { sampleOf(elt.second[pos]) = sampleOf(elt.first); }

          Tensor< GUM_SCALAR >* tensor2(
              const_cast< Tensor< GUM_SCALAR >* >(&working_bn->cpt(elt.second[pos])));
          tensor2->fillWith(var_cpt);
        }
      }

      for (const auto& elt: t1) {
        auto                  dSize = working_bn->variable(elt.first).domainSize();
        Tensor< GUM_SCALAR >* tensor(
            const_cast< Tensor< GUM_SCALAR >* >(&working_bn->cpt(elt.first)));
        std::vector< GUM_SCALAR > var_cpt(tensor->domainSize());

        for (Size pconf = 0; pconf < (*cpt)[elt.first].size(); pconf++) {
          Idx choosen_vertex = randomValue(random_generator, (*cpt)[elt.first][pconf].size());

          if (_infEs_::storeBNOpt_) { _binaryRep_(sampleOf(elt.first)[pconf], choosen_vertex); }

          for (decltype(dSize) mod = 0; mod < dSize; mod++) {
            var_cpt[pconf * dSize + mod] = (*cpt)[elt.first][pconf][choosen_vertex][mod];
          }
        }   // end of : pconf

        tensor->fillWith(var_cpt);

        auto t1esize = elt.second.size();

        for (decltype(t1esize) pos = 0; pos < t1esize; pos++) {
          if (_infEs_::storeBNOpt_) { sampleOf(elt.second[pos]) = sampleOf(elt.first); }

          Tensor< GUM_SCALAR >* tensor2(
              const_cast< Tensor< GUM_SCALAR >* >(&working_bn->cpt(elt.second[pos])));
          tensor2->fillWith(var_cpt);
        }
      }

      if (_infEs_::storeBNOpt_) { this->l_optimalNet_[this_thread]->setCurrentSample(sample); }
    } else {
      for (const auto node: this->nodes_) {
        auto                  dSize = working_bn->variable(node).domainSize();
        Tensor< GUM_SCALAR >* tensor(const_cast< Tensor< GUM_SCALAR >* >(&working_bn->cpt(node)));
        std::vector< GUM_SCALAR > var_cpt(tensor->domainSize());

        auto pConfs = (*cpt)[node].size();

        for (decltype(pConfs) pconf = 0; pconf < pConfs; pconf++) {
          Size nVertices      = Size((*cpt)[node][pconf].size());
          Idx  choosen_vertex = randomValue(random_generator, nVertices);

          if (_infEs_::storeBNOpt_) { _binaryRep_(sampleOf(node)[pconf], choosen_vertex); }

          for (decltype(dSize) mod = 0; mod < dSize; mod++) {
            var_cpt[pconf * dSize + mod] = (*cpt)[node][pconf][choosen_vertex][mod];
          }
        }   // end of : pconf

        tensor->fillWith(var_cpt);
      }

      if (_infEs_::storeBNOpt_) { this->l_optimalNet_[this_thread]->setCurrentSample(sample); }
    }
  }

  template < GUM_Numeric GUM_SCALAR, GUM_EvidenceLog2Inference BNInferenceEngine >
  void CNMonteCarloSampling< GUM_SCALAR, BNInferenceEngine >::_insertEvidence_(Size this_thread) {
    if (this->evidence_.size() == 0) { return; }

    BNInferenceEngine* inference_engine = this->l_inferenceEngine_[this_thread];

    IBayesNet< GUM_SCALAR >* working_bn = this->workingSet_[this_thread];

    List< const Tensor< GUM_SCALAR >* >* evi_list = this->workingSetE_[this_thread];

    if (evi_list->size() > 0) {
      for (const auto pot: *evi_list)
        inference_engine->addEvidence(*pot);
      return;
    }

    for (const auto& elt: this->evidence_) {
      auto p = new Tensor< GUM_SCALAR >;
      (*p) << working_bn->variable(elt.first);

      try {
        p->fillWith(elt.second);
      } catch (Exception const& err) {
        GUM_SHOWERROR(err)
        throw;
      }

      evi_list->insert(p);
    }

    if (evi_list->size() > 0) {
      for (const auto pot: *evi_list)
        inference_engine->addEvidence(*pot);
    }
  }

  template < GUM_Numeric GUM_SCALAR, GUM_EvidenceLog2Inference BNInferenceEngine >
  void CNMonteCarloSampling< GUM_SCALAR, BNInferenceEngine >::insertEvidenceFile(
      std::string_view path) {
    InferenceEngine< GUM_SCALAR >::insertEvidenceFile(path);
  }

}   // namespace gum::credal
