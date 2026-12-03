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

#ifndef GUM_CAUSAL_IMPACT_H
#define GUM_CAUSAL_IMPACT_H

#include <memory>
#include <string>
#include <vector>

#include <agrum/CM/tools/causalFormula.h>
#include <agrum/CM/tools/doCalculus.h>
#include <agrum/CM/tools/separation.h>

namespace gum {

  template < GUM_Numeric GUM_SCALAR >
  class CausalImpact;
  template < GUM_Numeric GUM_SCALAR >
  class Tensor;

  /**
   * Standalone helper that mirrors the Python function `causalImpact(...)`.
   * Returns: (symbolic CausalFormula, numeric Tensor, explanation string).
   * If not identifiable, the formula carries a null AST and the tensor is empty.
   */
  template < GUM_Numeric GUM_SCALAR >
  PYGUM_PUBLIC std::tuple< CausalImpact< GUM_SCALAR >, Tensor< GUM_SCALAR >, std::string >
               causalImpact(const CausalModel< GUM_SCALAR >&             cm,
                            const Set< std::string >&                    on,
                            const Set< std::string >&                    doing,
                            const Set< std::string >&                    knowing = Set< std::string >(),
                            const HashTable< std::string, std::string >& values
                            = HashTable< std::string, std::string >());

  /**
   * Same as causalImpact(cm, on, doing, knowing, values) with the values given by an instantiation
   * of variables of the model (a value being set by its label or by its index).
   */
  template < GUM_Numeric GUM_SCALAR >
  PYGUM_PUBLIC std::tuple< CausalImpact< GUM_SCALAR >, Tensor< GUM_SCALAR >, std::string >
               causalImpact(const CausalModel< GUM_SCALAR >& cm,
                            const Set< std::string >&        on,
                            const Set< std::string >&        doing,
                            const Set< std::string >&        knowing,
                            const Instantiation&             values);

  /**
   * @class CausalImpact
   * @brief Builds a CausalFormula for a query (d-sep -> backdoor -> frontdoor -> (optional)
   * do-calculus).
   *
   * With your CausalFormula’s API (no default ctor, non-assignable), we compute the
   * AST first and initialize `result` in the initializer list (single shot).
   */
  template < GUM_Numeric GUM_SCALAR >
  class CausalImpact {
    public:
    // --- Forwarded accessors for wrapping ---
    /// @brief Evaluates the formula's AST to compute the resulting probability distribution.
    Tensor< GUM_SCALAR > eval() const;

    /// @brief Generates a string representation of the formula's AST.
    std::string toString() const;

    /// @brief Generates a full LaTeX equation: Query = Formula.
    std::string toLatex(std::string_view doOperatorPrefix = "do(",
                        std::string_view doOperatorSuffix = ")") const;

    /**
     * @brief Generates a LaTeX representation of the original query, e.g., P(Y | do(X), Z).
     * @note This version does not yet support specific variable values.
     */
    std::string latexQuery(std::string_view doOperatorPrefix = "do(",
                           std::string_view doOperatorSuffix = ")") const;

    /**
     * @brief Whether the causal effect has been identified.
     *
     * Returns true iff this formula has a valid AST (i.e., identification
     * succeeded and evaluation is possible). When this returns false,
     * calling root() or eval() will throw.
     *
     * @return true if an identification AST exists, false otherwise.
     */
    [[nodiscard]] bool isIdentified() const noexcept;

    /**
     * @brief Access the root AST node of the identified formula.
     *
     * Use this to inspect the symbolic structure of the identified effect.
     * @warning This raises an exception if the effect is not identified.
     *
     * @throws gum::OperationNotAllowed if no AST is available (i.e., the effect
     *         is not identifiable with the current methods).
     * @return const ASTtree<GUM_SCALAR>& reference to the AST root.
     */
    const ASTtree< GUM_SCALAR >& root() const;

    // --- Accessors ---
    /**
     * @brief Access the underlying CausalFormula result.
     * @return const reference to the identified CausalFormula.
     */
    const CausalFormula< GUM_SCALAR >& getResult() const;

    const CausalModel< GUM_SCALAR >& cm() const;

    const NodeSet& on() const;

    const NodeSet& doing() const;

    const NodeSet& knowing() const;

    const std::string& explanation() const;

    /// Convenience: return names corresponding to stored node ids (sorted).
    std::vector< std::string > onNames() const;

    std::vector< std::string > doingNames() const;

    std::vector< std::string > knowingNames() const;

    /**
     * @brief Names of all the variables used by the identified formula (sorted).
     *
     * They include the variables of the query (on, doing, knowing) appearing in the formula and the
     * other variables it needs (adjustment set, mediators, summed-out variables).
     * @return the sorted names; empty if the effect is not identified
     */
    std::vector< std::string > formulaNames() const;

    /**
     * @brief Constructs a CausalImpact object using variable names.
     *
     * @param cm The causal model to use for identification.
     * @param on The set of variable names representing the outcome(s) of interest.
     * @param doing The set of variable names representing the intervention(s) (do-variables).
     * @param knowing The set of variable names representing observed covariates (optional).
     * @param directDoCalculus If true, bypasses Backdoor and Frontdoor and directly uses the ID
     * algorithm for identification.
     * @warning Setting directDoCalculus = true is NOT advisable. This will bypass the Backdoor and
     * Frontdoor criteria and use the ID algorithm directly.
     */
    CausalImpact(const CausalModel< GUM_SCALAR >& cm,
                 const Set< std::string >&        on,
                 const Set< std::string >&        doing,
                 const Set< std::string >&        knowing          = Set< std::string >(),
                 bool                             directDoCalculus = false);

    /**
     * @brief Constructs a CausalImpact object using node IDs.
     *
     * @param cm The causal model to use for identification.
     * @param on The set of node IDs representing the outcome(s) of interest.
     * @param doing The set of node IDs representing the intervention(s) (do-variables).
     * @param knowing The set of node IDs representing observed covariates (optional).
     * @param directDoCalculus If true, bypasses Backdoor and Frontdoor and directly uses the ID
     * algorithm for identification.
     * @warning Setting directDoCalculus = true is NOT advisable. This will bypass the Backdoor and
     * Frontdoor criteria and use the ID algorithm directly.
     */
    CausalImpact(const CausalModel< GUM_SCALAR >& cm,
                 const NodeSet&                   on,
                 const NodeSet&                   doing,
                 const NodeSet&                   knowing          = NodeSet(),
                 bool                             directDoCalculus = false);

    /// Copy/move constructors — defaulted; require CausalFormula to be copy/move-constructible.
    CausalImpact(const CausalImpact&) = default;
    CausalImpact(CausalImpact&&)      = default;

    private:
    /// If true, skip backdoor/frontdoor and use do-calculus directly
    bool _directDoCalculus_ = false;

    /// Identified symbolic formula. If not identifiable, its AST may be nullptr and
    /// its explanation string (6th ctor arg) will say so.
    CausalFormula< GUM_SCALAR > _resultFormula_;


    // helpers
    static Set< std::string > _idsToNames_(const CausalModel< GUM_SCALAR >& cm, const NodeSet& ids);
    static NodeSet            _namesToIds_(const CausalModel< GUM_SCALAR >& cm,
                                           const Set< std::string >&        names);
    static bool               _disjoint_(const Set< std::string >& a,
                                         const Set< std::string >& b,
                                         const Set< std::string >& c);

    // core builders that return the fully-formed formula (for initializer list)
    static CausalFormula< GUM_SCALAR > _buildFromNames_(const CausalModel< GUM_SCALAR >& cm,
                                                        const Set< std::string >&        on,
                                                        const Set< std::string >&        doing,
                                                        const Set< std::string >&        knowing,
                                                        bool directDoCalculus);

    static CausalFormula< GUM_SCALAR > _buildFromIds_(const CausalModel< GUM_SCALAR >& cm,
                                                      const NodeSet&                   on,
                                                      const NodeSet&                   doing,
                                                      const NodeSet&                   knowing,
                                                      bool directDoCalculus);
  };

  /**
   * @brief Creates an instance for a tensor based on a HashTable.
   *
   * @param tensor The target tensor whose variables define the instantiation’s scope.
   * @param values Mapping from variable name to label; a variable which is not a dimension of
   * @p tensor is skipped (for instance a cause d-separated from the effect).
   * @return A gum::Instantiation positioned according to @p values, on the dimensions of @p tensor
   * found in @p values.
   *
   * @throws OutOfBounds If a label in @p values is not in the domain of its variable (NotFound for
   * a RangeVariable).
   */
  template < GUM_Numeric GUM_SCALAR >
  inline Instantiation
      makeInstantiationFromValues(const Tensor< GUM_SCALAR >&                  tensor,
                                  const HashTable< std::string, std::string >& values);

  /**
   * @brief The labels of the values of an instantiation, by name of variable.
   *
   * @param values an instantiation (the value of each variable being the index of its label)
   * @return the mapping from the name of each variable of @p values to the label of its value
   */
  GUM_PUBLIC_CM HashTable< std::string, std::string >
                labelsOfInstantiation(const Instantiation& values);


#ifndef GUM_NO_EXTERN_TEMPLATE_CLASS
  GUM_IGNORE_ATTRIBUTES_BEGIN
  extern template class GUM_PUBLIC_CM CausalImpact< double >;
  GUM_IGNORE_ATTRIBUTES_END
#endif

}   // namespace gum

#include <agrum/CM/causalImpact_tpl.h>

#endif   // GUM_CAUSAL_IMPACT_H
