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

// CN-owned %extend blocks, split out of forUsing.i -- see forUsingBN.i for why:
// forUsing.i's blanket inclusion by every module caused each module to redundantly
// reinstantiate every other module's %extend blocks. Only aGrUM_wrap_CN.i %include's
// this file.

ADD_APPROXIMATIONSCHEME_API(gum::ApproximationScheme,gum::credal::CNMonteCarloSampling<double>)
ADD_APPROXIMATIONSCHEME_API(gum::ApproximationScheme,gum::credal::CNLoopyPropagation<double>)
ADD_APPROXIMATIONSCHEME_API(gum::ApproximationScheme,gum::credal::CNGL2U<double>)

%define ADD_CREDALINFERENCEENGINE_API(classname)
%extend classname  {
 Tensor<double> posteriorMax ( const NodeId id ) const {
    return self->gum::credal::InferenceEngine<double>::posteriorMax(id);
  }
  Tensor<double> posteriorMin ( const NodeId id ) const {
    return self->gum::credal::InferenceEngine<double>::posteriorMin(id);
  }
  Tensor<double> posteriorMax ( const std::string name ) const {
    return self->gum::credal::InferenceEngine<double>::posteriorMax(name);
  }
  Tensor<double> posteriorMin ( const std::string name) const {
    return self->gum::credal::InferenceEngine<double>::posteriorMin(name);
  }
  std::pair< gum::Tensor< double >, gum::Tensor< double > > posteriorBounds ( const NodeId id ) const {
    return self->gum::credal::InferenceEngine<double>::posteriorBounds(id);
  }
  std::pair< gum::Tensor< double >, gum::Tensor< double > > posteriorBounds ( const std::string& name ) const {
    return self->gum::credal::InferenceEngine<double>::posteriorBounds(name);
  }
  void setNumberOfThreads(gum::Size nb) {
    self->gum::credal::InferenceEngine<double>::setNumberOfThreads(nb);
  }
  gum::Size getNumberOfThreads() const {
    return self->gum::credal::InferenceEngine<double>::getNumberOfThreads();
  }
  bool isGumNumberOfThreadsOverriden() const {
    return self->gum::credal::InferenceEngine<double>::isGumNumberOfThreadsOverriden();
  }
  void storeVertices(const bool value) {
    self->gum::credal::InferenceEngine<double>::storeVertices(value);
  }
  bool storeVertices() const {
    return self->gum::credal::InferenceEngine<double>::storeVertices();
  }
  void saveVertices(const std::string& path) const {
    self->gum::credal::InferenceEngine<double>::saveVertices(path);
  }
  std::string posteriorsToString() const {
    return self->gum::credal::InferenceEngine<double>::posteriorsToString();
  }
  double expectationMin ( const NodeId id ) const {
    return self->gum::credal::InferenceEngine<double>::expectationMin(id);
  }
  double expectationMax ( const NodeId id ) const {
    return self->gum::credal::InferenceEngine<double>::expectationMax(id);
  }
  double expectationMin ( const std::string& varName ) const {
    return self->gum::credal::InferenceEngine<double>::expectationMin(varName);
  }
  double expectationMax ( const std::string& varName ) const {
    return self->gum::credal::InferenceEngine<double>::expectationMax(varName);
  }
  const std::vector< double >& dynamicExpectationMax ( const std::string& varName ) const {
    return self->gum::credal::InferenceEngine<double>::dynamicExpectationMax(varName);
  }
  const std::vector< double >& dynamicExpectationMin ( const std::string& varName ) const {
    return self->gum::credal::InferenceEngine<double>::dynamicExpectationMin(varName);
  }
  void eraseAllEvidence() {
    self->gum::credal::InferenceEngine<double>::eraseAllEvidence();
  }
  void invalidateTensors() {
    self->gum::credal::InferenceEngine<double>::invalidateTensors();
  }
  //######## EVIDENCE ##########
  //############################
  void addEvidence( const NodeId id, const Idx val ) {
    self->gum::credal::InferenceEngine<double>::addEvidence(id,val);
  }
  void addEvidence( const std::string& nodeName, const Idx val ) {
    self->gum::credal::InferenceEngine<double>::addEvidence(nodeName,val);
  }
  void addEvidence( const NodeId id, const std::string& val ) {
    self->gum::credal::InferenceEngine<double>::addEvidence(id,val);
  }

  void addEvidence( const std::string& nodeName, const std::string& val ) {
    self->gum::credal::InferenceEngine<double>::addEvidence(nodeName,val);
  }

  void addEvidence( const NodeId id,const std::vector<double>& vals ) {
    self->gum::credal::InferenceEngine<double>::addEvidence(id,vals);
  }
  void addEvidence( const std::string& nodeName,
                   const std::vector<double>& vals ) {
    self->gum::credal::InferenceEngine<double>::addEvidence(nodeName,vals);
  }
  void addEvidence(const gum::Tensor<double>& p) {
    self->gum::credal::InferenceEngine<double>::addEvidence(p);
  }
  void chgEvidence( const NodeId id, const Idx val ) {
    self->gum::credal::InferenceEngine<double>::chgEvidence(id,val);
  }
  void chgEvidence( const std::string& nodeName, const Idx val ) {
    self->gum::credal::InferenceEngine<double>::chgEvidence(nodeName,val);
  }
  void chgEvidence( const NodeId id, const std::string& val ) {
    self->gum::credal::InferenceEngine<double>::chgEvidence(id,val);
  }
  void chgEvidence( const std::string& nodeName, const std::string& val ) {
    self->gum::credal::InferenceEngine<double>::chgEvidence(nodeName,val);
  }
  void chgEvidence( const NodeId id,const std::vector<double>& vals ) {
    self->gum::credal::InferenceEngine<double>::chgEvidence(id,vals);
  }
  void chgEvidence( const std::string& nodeName, const std::vector<double>& vals ) {
    self->gum::credal::InferenceEngine<double>::chgEvidence(nodeName,vals);
  }
  void chgEvidence(const gum::Tensor<double>& p) {
    self->gum::credal::InferenceEngine<double>::chgEvidence(p);
  }
  void eraseEvidence( const NodeId id ) {
    self->gum::credal::InferenceEngine<double>::eraseEvidence(id);
  }
  void eraseEvidence( const std::string& nodeName ) {
    self->gum::credal::InferenceEngine<double>::eraseEvidence(nodeName);
  }
  bool hasEvidence() const {
    return self->gum::credal::InferenceEngine<double>::hasEvidence();
  }
  bool hasEvidence( const NodeId id ) const {
    return self->gum::credal::InferenceEngine<double>::hasEvidence(id);
  }
  bool hasEvidence( const std::string& nodeName ) const {
    return self->gum::credal::InferenceEngine<double>::hasEvidence(nodeName);
  }
  gum::Size nbrEvidence() const {
    return self->gum::credal::InferenceEngine<double>::nbrEvidence();
  }
}
%enddef
ADD_CREDALINFERENCEENGINE_API(gum::credal::CNMonteCarloSampling<double>)
ADD_CREDALINFERENCEENGINE_API(gum::credal::CNLoopyPropagation<double>)
ADD_CREDALINFERENCEENGINE_API(gum::credal::CNGL2U<double>)

%define ADD_CN_INFERENCE_API(classname...)
%extend classname {
  const CredalNet< double >& credalNet() const { return self->gum::credal::InferenceEngine<double>::credalNet(); }
}
%enddef
ADD_CN_INFERENCE_API(gum::credal::CNMonteCarloSampling<double>)
ADD_CN_INFERENCE_API(gum::credal::CNLoopyPropagation<double>)
ADD_CN_INFERENCE_API(gum::credal::CNGL2U<double>)
