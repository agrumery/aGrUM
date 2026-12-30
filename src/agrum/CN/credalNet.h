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


#ifndef GUM_CREDAL_NET_H
#define GUM_CREDAL_NET_H

/**
 * @file
 * @brief Class representing Credal Networks
 * @author Matthieu HOURBRACQ and Pierre-Henri WUILLEMIN(_at_LIP6) and Christophe GONZALES(_at_AMU)
 */

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <format>
#include <fstream>
#include <functional>
#include <iostream>
#include <numeric>
#include <set>
#include <string>
#include <string_view>
#include <utility>   /// c++11 stuff, like declval ( decltype from prototype without a default constructor )
#include <vector>

#include <agrum/agrum.h>

#include <agrum/base/core/math/pow.h>   // custom pow functions with integers, faster implementation
#include <agrum/base/core/threads/threadExecutor.h>
#include <agrum/base/core/threads/threads.h>
#include <agrum/base/variables/rangeVariable.h>
#include <agrum/BN/io/BIF/BIFReader.h>
#include <agrum/BN/io/BIF/BIFWriter.h>
#include <agrum/BN/io/GUM/GumBNReader.h>
#include <agrum/CN/polytope/LpInterface.h>
#include <agrum/CN/tools/intervalMessage.h>

namespace gum {
  namespace dot {
    class DotOptions;
  }   // namespace dot

  namespace credal {
    template < GUM_Numeric GUM_SCALAR >
    class GumCNReader;

    /**
     * @class CredalNet
     * @headerfile credalNet.h <agrum/CN/credalNet.h>
     * @brief Class template representing a Credal Network.
     * @ingroup cn_group
     * @tparam GUM_SCALAR A floating type ( float, GUM_SCALAR, long GUM_SCALAR
     * ... ).
     * @author Matthieu HOURBRACQ and Pierre-Henri WUILLEMIN(_at_LIP6)
     */
    template < GUM_Numeric GUM_SCALAR >
    class CredalNet {
      public:
      /**
       * @brief NodeType to speed-up computations in some algorithms
       * @deprecated Indic is deprecated after 3.5.1: the indicator nodes are internal to
       * BinarizedNet (isIndicator()), nodeType() never returns it
       */
      enum class NodeType : char {
        Precise,
        Credal,
        Vacuous,
        Indic [[deprecated("NodeType::Indic is deprecated after 3.5.1, the indicator nodes are "
                           "internal to BinarizedNet")]]
      };

      /**
       * @brief How the credal set of a row of a CPT was given; its vertices are deduced from it.
       *
       * Vertices: setVertices(), setAllVertices(); Intervals: setInterval(), setAllIntervals(), the
       * constructors, contaminate(), learnImpreciseDirichletModel(); LinearConstraints:
       * setLinearConstraints().
       */
      enum class CredalSetSpecification : char { Vertices, Intervals, LinearConstraints };

      /// the linear constraints A x <= b and Aeq x = beq on the probabilities x of a row of a CPT
      struct LinearConstraints {
        std::vector< std::vector< GUM_SCALAR > > A;
        std::vector< GUM_SCALAR >                b;
        std::vector< std::vector< GUM_SCALAR > > Aeq;
        std::vector< GUM_SCALAR >                beq;
      };

      /// @name Constructors / Destructors
      /// @{

      /**
       * Constructor used to create a CredalNet step by step, i.e. node by node,
       * arc
       * by arc, manually filling tensors.
       */
      CredalNet();

      /**
       * Constructor for interval defined credal network which takes 2 BayesNet
       * file path. One can also provide a single BayesNet to perturb it's
       * probability distributions into credal sets according to another BayesNet
       * containing the amount cases, for each node, of each parent
       * instantiation met during learning, i.e. \f$ p(X = 0 \mid pa(X) = j) =
       * N_{pa(X) = j} \f$.
       *
       * The format of a file is given by its extension (case ignored): <tt>.bif</tt>,
       * <tt>.jgum</tt> (GUM text format) or <tt>.bgum</tt> (GUM binary format).
       *
       * @param src_min_num The path to a BayesNet which contains lower
       *probabilities.
       * @param src_max_den The ( optional ) path to a BayesNet which contains
       *upper probabilities.
       * @throw InvalidArgument if the extension of a file is not bif, jgum or bgum, or if the two
       * networks do not have the same variables, labels and parents (their order does not matter,
       * except for the labels)
       * @throw FatalError if a file has errors (syntax, ...), with the errors of its reader
       */
      CredalNet(std::string_view src_min_num, std::string_view src_max_den = "");

      /**
       * Constructor for interval defined credal network which takes 2 BayesNet.
       * One can also provide a single BayesNet in order to perturb it's
       * probability distributions into credal sets according to another BayesNet
       * containing the number of cases, for each node, of each parent
       * instantiation met during learning, i.e. \f$ p(X = 0 \mid pa(X) = j) =
       * N_{pa(X) = j} \f$.
       *
       * @param src_min_num The BayesNet which contains lower probabilities.
       * @param src_max_den The ( optional ) BayesNet which contains upper
       *probabilities.
       * @throw InvalidArgument if the two networks do not have the same variables, labels and
       * parents (their order does not matter, except for the labels)
       */
      CredalNet(const BayesNet< GUM_SCALAR >& src_min_num,
                const BayesNet< GUM_SCALAR >& src_max_den = BayesNet< GUM_SCALAR >());

      /**
       * A credal network around a Bayes net: each probability p of its CPTs becomes the interval
       * [max(0, p - delta), min(1, p + delta)]; the credal sets are checked (checkCredalSets()).
       * The CPTs of srcBN() are those of bn.
       * @throw InvalidArgument if delta is not in [0, 1]
       */
      static CredalNet< GUM_SCALAR > fromBNWithMargin(const BayesNet< GUM_SCALAR >& bn,
                                                      GUM_SCALAR                    delta);

      /**
       * The epsilon-contamination of a Bayes net: each distribution P of its CPTs becomes the set
       * {(1 - epsilon) P + epsilon Q, Q any distribution}, i.e. each probability p becomes the
       * interval [(1 - epsilon) p, (1 - epsilon) p + epsilon]; the credal sets are checked
       * (checkCredalSets()). The CPTs of srcBN() are those of bn.
       * @throw InvalidArgument if epsilon is not in [0, 1]
       */
      static CredalNet< GUM_SCALAR > fromBNWithContamination(const BayesNet< GUM_SCALAR >& bn,
                                                             GUM_SCALAR                    epsilon);

      /// copy constructor (deep copy; same node ids)
      CredalNet(const CredalNet< GUM_SCALAR >& from);

      /// move constructor (from is left empty)
      CredalNet(CredalNet< GUM_SCALAR >&& from) noexcept;

      /// copy operator (deep copy)
      CredalNet< GUM_SCALAR >& operator=(const CredalNet< GUM_SCALAR >& from);

      /// move operator (from is left empty)
      CredalNet< GUM_SCALAR >& operator=(CredalNet< GUM_SCALAR >&& from) noexcept;

      /**
       * Destructor.
       */
      ~CredalNet();

      /// @}

      /// @name Credal network creation
      /// @{

      /**
       * @brief Adds a discrete node into the network
       * @param name The name of the discrete variable to be added
       * @param card The cardinality of the variable
       * @return The \c NodeId of the variable in the network
       */
      NodeId addVariable(std::string_view name, const Size& card);

      /**
       * @brief Adds an arc between two nodes.
       * @param tail The \c NodeId of the tail node
       * @param head The \c NodeId of the head node
       */
      void addArc(const NodeId& tail, const NodeId& head);

      /**
       * @brief addArc() for nodes given by their names
       * @throw NotFound if no variable is named \c tail or \c head
       */
      void addArc(std::string_view tail, std::string_view head);

      /**
       * @brief %Set the vertices of the credal sets ( all of the conditionals )
       *of a
       *given node
       * @param id The \c NodeId of the node
       * @param cpt The vertices of every credal set ( for each instantiation of
       *the
       *parents )
       *
       * @warning minBN() and maxBN() get the envelope of the vertices (the minimum and the maximum
       * of each probability), which contains more distributions than the credal set.
       *
       * First dimension is instantiation position ( from 0 to K - 1 ).
       * Second is the credal set vertice index
       * Third is the vertex
       *
       * Replaces the vertices already set for this node.
       * @throw CPTError if a vertex has a value outside [0, 1] or does not sum to one
       * @throw SizeError if there is not one credal set per row of the CPT, with at least one
       * vertex, and one value per state in each vertex
       */
      void setAllVertices(const NodeId&                                                  id,
                          const std::vector< std::vector< std::vector< GUM_SCALAR > > >& cpt);

      /**
       * @brief setAllVertices() for a node given by its name
       * @throw NotFound if no variable is named \c name
       */
      void setAllVertices(std::string_view                                               name,
                          const std::vector< std::vector< std::vector< GUM_SCALAR > > >& cpt);

      /**
       * @brief %Set the vertices of one credal set of a given node ( any
       *instantiation index )
       * @param id The \c NodeId of the node
       * @param entry The index of the instantiation ( from 0 to K - 1 )
       *excluding
       *the given node ( only the parents are used to compute the index of the
       *credal
       *set )
       * @param cpt The vertices of every credal set ( for each instantiation of
       *the
       *parents )
       *
       * Use this with either \c LRSWrapper or \c LpInterface to get the
       *vertices of
       *a credal set represented by linear constraints.
       * @warning minBN() and maxBN() get the envelope of the vertices (the minimum and the maximum
       * of each probability), which contains more distributions than the credal set.
       *
       * Replaces the vertices already set for this credal set.
       * @throw CPTError if a vertex has a value outside [0, 1] or does not sum to one
       * @throw OutOfBounds if entry is not a row of its CPT
       * @throw SizeError if there is no vertex, or not one value per state in a vertex
       */
      void setVertices(const NodeId&                                   id,
                       const Size&                                     entry,
                       const std::vector< std::vector< GUM_SCALAR > >& cpt);

      /**
       * @brief %Set the vertices of one credal set of a given node ( any
       *instantiation )
       * @param id The \c NodeId of the node
       * @param ins The \c Instantiation ( only the parents matter to find the
       *credal
       *set index )
       * @param cpt The vertices of every credal set ( for each instantiation of
       *the
       *parents )
       *
       * Use this with either \c LRSWrapper or \c LpInterface to get the
       *vertices of a credal set represented by linear constraints.
       * @warning minBN() and maxBN() get the envelope of the vertices (the minimum and the maximum
       * of each probability), which contains more distributions than the credal set.
       *
       * Replaces the vertices already set for this credal set.
       *
       * @note we forget the master ref of \c ins to check variable order in the
       *instantiation ( to get index ), therefore we pass it by value
       * @throw CPTError if a vertex has a value outside [0, 1] or does not sum to one
       * @throw OperationNotAllowed if the variables of ins are not those of the CPT
       * @throw SizeError if there is no vertex, or not one value per state in a vertex
       */
      void setVertices(const NodeId&                                   id,
                       Instantiation                                   ins,
                       const std::vector< std::vector< GUM_SCALAR > >& cpt);

      /**
       * @brief setVertices() (from an instantiation index) for a node given by its name
       * @throw NotFound if no variable is named \c name
       */
      void setVertices(std::string_view                                name,
                       const Size&                                     entry,
                       const std::vector< std::vector< GUM_SCALAR > >& cpt);

      /**
       * @brief setVertices() (from an instantiation) for a node given by its name
       * @throw NotFound if no variable is named \c name
       */
      void setVertices(std::string_view                                name,
                       Instantiation                                   ins,
                       const std::vector< std::vector< GUM_SCALAR > >& cpt);

      /**
       * @brief %Set one credal set of a given node from linear constraints on its probabilities.
       *
       * The credal set of the node X given the instantiation of index \c entry of its parents is
       * the polytope of the vectors x of probabilities of the states of X (x >= 0, sum of x = 1)
       * such that A x <= b and Aeq x = beq. Its vertices are computed (lrs) and set by
       * setVertices().
       *
       * @warning lrs works on fractions: each coefficient of the constraints is approximated within
       * the key core.epsilonStandard of the configuration (1e-6 by default), so a smaller bound may
       * become 0. The vertices of intervals (setInterval()) are computed without this rounding.
       *
       * @param id The \c NodeId of the node
       * @param entry The index of the instantiation of the parents ( from 0 to K - 1 )
       * @param A The coefficients of the inequalities: one row per inequality, one column per
       * state of X (in the order of its states)
       * @param b The right hand sides of the inequalities (one per row of \c A)
       * @param Aeq The coefficients of the equalities (same layout as \c A)
       * @param beq The right hand sides of the equalities (one per row of \c Aeq)
       * @throw InvalidArgument if the sizes of \c A, \c b, \c Aeq and \c beq do not match, or if
       * the constraints have no solution
       * @throw OutOfBounds if entry is not a row of its CPT
       * Replaces the vertices already set for this credal set.
       */
      void setLinearConstraints(const NodeId&                                   id,
                                const Size&                                     entry,
                                const std::vector< std::vector< GUM_SCALAR > >& A,
                                const std::vector< GUM_SCALAR >&                b,
                                const std::vector< std::vector< GUM_SCALAR > >& Aeq = {},
                                const std::vector< GUM_SCALAR >&                beq = {});

      /**
       * @brief setLinearConstraints() for the instantiation \c ins of the parents
       * @param ins The \c Instantiation ( only the parents matter to find the credal set )
       */
      void setLinearConstraints(const NodeId&                                   id,
                                Instantiation                                   ins,
                                const std::vector< std::vector< GUM_SCALAR > >& A,
                                const std::vector< GUM_SCALAR >&                b,
                                const std::vector< std::vector< GUM_SCALAR > >& Aeq = {},
                                const std::vector< GUM_SCALAR >&                beq = {});

      /**
       * @brief setLinearConstraints() (from an instantiation index) for a node given by its name
       * @throw NotFound if no variable is named \c name
       */
      void setLinearConstraints(std::string_view                                name,
                                const Size&                                     entry,
                                const std::vector< std::vector< GUM_SCALAR > >& A,
                                const std::vector< GUM_SCALAR >&                b,
                                const std::vector< std::vector< GUM_SCALAR > >& Aeq = {},
                                const std::vector< GUM_SCALAR >&                beq = {});

      /**
       * @brief setLinearConstraints() (from an instantiation) for a node given by its name
       * @throw NotFound if no variable is named \c name
       */
      void setLinearConstraints(std::string_view                                name,
                                Instantiation                                   ins,
                                const std::vector< std::vector< GUM_SCALAR > >& A,
                                const std::vector< GUM_SCALAR >&                b,
                                const std::vector< std::vector< GUM_SCALAR > >& Aeq = {},
                                const std::vector< GUM_SCALAR >&                beq = {});

      /**
       * @brief %Set the interval constraints of the credal sets of a given node
       *(all instantiations )
       * @param id The \c NodeId of the node
       * @param lower The lower value for each probability in correct order
       * @param upper The upper value for each probability in correct order
       *
       * The vertices of the credal sets are computed at once (lrs).
       * @throw CPTError if a lower bound is greater than its upper bound
       * @throw InvalidArgument if the intervals contain no probability distribution
       * @throw SizeError if there is not one lower and one upper bound per value of the CPT
       *
       * @warning : DOES change the \c BayesNet (s) associated to this credal
       *net !
       * @note we forget the master ref of \c ins to check variable order in the
       *instantiation ( to get index ), therefore we pass it by value
       * @throw InvalidArgument if a bound is NaN; the bounds outside [0, 1] are brought back into
       * [0, 1] (the same credal set)
       */
      void setAllIntervals(const NodeId&                    id,
                           const std::vector< GUM_SCALAR >& lower,
                           const std::vector< GUM_SCALAR >& upper);

      /**
       * @brief %Set the interval constraints of a credal set of a given node (
       *from an instantiation index )
       * @param id The \c NodeId of the node
       * @param entry The index of the instantiation excluding the given node (
       * only the parents are used to compute the index of the credal set )
       * @param lower The lower value for each probability in correct order
       * @param upper The upper value for each probability in correct order
       *
       * The vertices of the credal sets are computed at once (lrs).
       * @throw CPTError if a lower bound is greater than its upper bound
       * @throw InvalidArgument if the intervals contain no probability distribution
       * @throw OutOfBounds if entry is not a row of its CPT
       * @throw SizeError if there is not one lower and one upper bound per state
       *
       * @warning : DOES change the \c BayesNet (s) associated to this credal
       *net !
       * @note we forget the master ref of \c ins to check variable order in the
       *instantiation ( to get index ), therefore we pass it by value
       * @throw InvalidArgument if a bound is NaN; the bounds outside [0, 1] are brought back into
       * [0, 1] (the same credal set)
       */
      void setInterval(const NodeId&                    id,
                       const Idx&                       entry,
                       const std::vector< GUM_SCALAR >& lower,
                       const std::vector< GUM_SCALAR >& upper);

      /**
       * @brief %Set the interval constraints of a credal sets of a given node (
       *from
       *an instantiation )
       * @param id The \c NodeId of the node
       * @param ins The \c Instantiation
       * @param lower The lower value for each probability in correct order
       * @param upper The upper value for each probability in correct order
       *
       * The vertices of the credal sets are computed at once (lrs).
       * @throw CPTError if a lower bound is greater than its upper bound
       * @throw InvalidArgument if the intervals contain no probability distribution
       * @throw OperationNotAllowed if the variables of ins are not those of the CPT
       * @throw SizeError if there is not one lower and one upper bound per state
       *
       * @warning : DOES change the \c BayesNet (s) associated to this credal
       *net !
       * @note we forget the master ref of \c ins to check variable order in the
       *instantiation ( to get index ), therefore we pass it by value
       * @throw InvalidArgument if a bound is NaN; the bounds outside [0, 1] are brought back into
       * [0, 1] (the same credal set)
       */
      void setInterval(const NodeId&                    id,
                       Instantiation                    ins,
                       const std::vector< GUM_SCALAR >& lower,
                       const std::vector< GUM_SCALAR >& upper);

      /**
       * @brief setAllIntervals() for a node given by its name
       * @throw NotFound if no variable is named \c name
       */
      void setAllIntervals(std::string_view                 name,
                           const std::vector< GUM_SCALAR >& lower,
                           const std::vector< GUM_SCALAR >& upper);

      /**
       * @brief setInterval() (from an instantiation index) for a node given by its name
       * @throw NotFound if no variable is named \c name
       */
      void setInterval(std::string_view                 name,
                       const Idx&                       entry,
                       const std::vector< GUM_SCALAR >& lower,
                       const std::vector< GUM_SCALAR >& upper);

      /**
       * @brief setInterval() (from an instantiation) for a node given by its name
       * @throw NotFound if no variable is named \c name
       */
      void setInterval(std::string_view                 name,
                       Instantiation                    ins,
                       const std::vector< GUM_SCALAR >& lower,
                       const std::vector< GUM_SCALAR >& upper);

      /**
       * @brief %Get an \c Instantiation from a node id, useful to fill the
       * constraints of the network
       * @param id The \c NodeId we want an instantiation from
       * @return The instantiation
       */
      Instantiation cptInstantiation(const NodeId& id);

      /**
       * @brief cptInstantiation() for a node given by its name
       * @throw NotFound if no variable is named \c name
       */
      Instantiation cptInstantiation(std::string_view name);

      /**
       * @brief %Get the cardinality of a node
       * @param id The \c NodeId of the node
       * @return The cardinality of the node
       */
      Size domainSize(const NodeId& id);

      /**
       * @brief domainSize() for a node given by its name
       * @throw NotFound if no variable is named \c name
       */
      Size domainSize(std::string_view name);

      /// @}

      /// @name Public manipulation methods
      /// @{

      /**
       * Perturbates the BayesNet provided as input for this CredalNet by
       *generating intervals instead of point probabilities and then computes each
       *vertex of each credal set.
       *
       * The perturbations are done according to the number of cases met for
       *each node and each of it's parent instantiation, i.e. \f$ \epsilon =
       *\beta^{ln(N_{pa(X) = j} + 1)} \f$ is the imprecision introduced which
       *leads to \f$ \underline{p}(X = i \mid pa(X) = j) = (1 - \epsilon) p(X = i
       *\mid pa(X) = j) \f$ and \f$ \overline{p}(X = i \mid pa(X) = j)
       *=\underline{p}(X =i \mid pa(X) = j) + \epsilon \f$. Use this method when
       *using a single BayesNet storing counts of events with \c oneNet set to \c
       *TRUE or when using two BayesNet, one with lower probabilities and one with
       *upper probabilities, with \c oneNet set to \c FALSE.
       *
       * @param beta The beta used to perturbate the network. \f$ 0 \leq \beta
       *\leq 1 \f$.
       * @param oneNet Boolean used as a flag. %Set to \c TRUE if one BayesNet
       * if provided with counts, to \c FALSE if two BayesNet are provided; one
       *with probabilities (the lower net) and one with denominators over the first
       *modalities (the upper net).
       * @param keepZeroes Boolean used as a flag as whether or not -
       *respectively \c TRUE or \c FALSE - we keep zeroes as zeroes. Default is \c
       *FALSE, i.e. zeroes are not kept.
       * @throw InvalidArgument if beta is not in [0, 1]; nothing is changed if an error is raised
       */
      void contaminate(GUM_SCALAR beta, bool oneNet, bool keepZeroes);
      void contaminate(GUM_SCALAR beta, bool oneNet);


      /**
       * Normalize counts of a BayesNet storing counts of each events such that
       *no probability is 0.
       *
       * Use this method when using a single BayesNet storing counts of events.
       * Lagrange normalization. This call is irreversible and modify counts
       *stored by \c  _src_bn_.
       *
       * Doest not performs computations of the parameters but keeps normalized
       *counts of events only. Call \c learnImpreciseDirichletModel to compute the probabilities
       *(with any parameter value).
       */
      void lagrangeNormalization();

      /**
       * Learns parameters from a BayesNet storing counts of events.
       *
       * Use this method when using a single BayesNet storing counts of events.
       * IDM model if \c s > 0, standard point probability if \c s = 0 (default
       *value if none precised).
       * @param s The IDM parameter.
       * @param keepZeroes Boolean used as a flag as whether or not -
       *respectively \c TRUE or \c FALSE - we keep zeroes as zeroes. Default is \c
       *FALSE, i.e. zeroes are not kept.
       * @throw InvalidArgument if a row has no count (s = 0 or keepZeroes); nothing is changed if
       * an error is raised
       */
      void learnImpreciseDirichletModel(const Idx s = 0, const bool keepZeroes = false);

      /// @}

      // other utility member methods
      // PH void saveCNet ( const std::string &cn_path ) const;
      // PH void loadCNet ( const std::string &src_cn_path );

      /**
       * Save minBN() and maxBN() in two BIF files.
       *
       * @param min_path The path to save the BayesNet which contains the lower
       *probabilities of each node X, i.e. \f$ \underline{p}(X = i \mid pa(X) =
       *j)
       *\f$.
       * @param max_path The path to save the BayesNet which contains the upper
       *probabilities of each node X, i.e. \f$ \overline{p}(X = i \mid pa(X) =
       *j)
       *\f$.
       * @deprecated deprecated after 3.5.1: save minBN() and maxBN() (the credal sets given by
       * their vertices are replaced by their envelopes), or the credal net with GumCNWriter
       */
      [[deprecated(
          "saveBNsMinMax is deprecated after 3.5.1, save minBN() and maxBN(), or use GumCNWriter, "
          "instead")]] void
          saveBNsMinMax(std::string_view min_path, std::string_view max_path);

      // PH void vacants ( int &result ) const;
      // PH void notVacants ( int &result ) const;
      // PH void averageVertices ( GUM_SCALAR &result ) const;

      /**
       * @brief Returns a one-line summary of this CredalNet (the current one if any, the source one
       * otherwise).
       *
       * Its numbers of nodes and arcs, its domain size and its number of vertices (all the rows of
       * all the credal CPTs, and the largest number for a row), e.g.
       * `CredalNet{nodes: 3, arcs: 2, domainSize: 8, vertices: 14 (max 4 per row)}`.
       */
      std::string toString() const;

      /**
       * @return Returns the vertices of the credal sets of every row of every CPT of this CredalNet
       * (the current one if any, the source one otherwise), one row per line.
       */
      std::string verticesToString() const;

      /**
       * @return Returns a dot representation of the graph of this CredalNet (the current one if
       * any, the source one otherwise).
       *
       * The nodes are named after the variables, drawn as heptagons with the tooltip "(id) name",
       * with the colors of the section `credalnet` of the configuration.
       */
      std::string toDot() const;

      /**
       * @return Returns a dot representation of the graph of this CredalNet, with the options given
       * by the caller, indexed by the identifiers of the nodes of the graph.
       */
      std::string toDot(const dot::DotOptions& options) const;
      // PH void toPNG ( const std::string &png_path ) const;

      /**
       * Store the lower and upper probabilities of each node X over the "true" modality, i.e.
       * respectively \f$ \underline{p}(X = 1 \mid pa(X) = j) \f$ and
       * \f$ \overline{p}(X = 1 \mid pa(X) = j) \f$ (binary networks).
       *
       * @deprecated deprecated after 3.5.1: CNLoopyPropagation computes these bounds itself
       */
      [[deprecated(
          "computeBinaryCPTMinMax is deprecated after 3.5.1, CNLoopyPropagation computes the "
          "bounds of the binary nodes itself")]] void
          computeBinaryCPTMinMax();

      /// @name Getters and setters
      /// @{
      /**
       * @return Returns a constant reference to the original BayesNet (used as
       * a
       * DAG, its CPTs do not matter).
       */
      const BayesNet< GUM_SCALAR >& srcBN() const;

      /**
       * @brief The lower probabilities of the credal sets, as a Bayes net (its CPTs are not
       * normalized).
       *
       * A credal set given by intervals (setInterval(), setAllIntervals() or the constructors)
       * gives its lower bounds. A credal set given by its vertices (setVertices(),
       * setAllVertices(), setLinearConstraints()) gives the minimum of each probability over its
       * vertices: the lower bound of its envelope, which contains more distributions than the
       * credal set itself.
       */
      const BayesNet< GUM_SCALAR >& minBN() const;

      /**
       * @brief The upper probabilities of the credal sets, as a Bayes net (its CPTs are not
       * normalized).
       *
       * Same as minBN() with the upper bounds (the maximum of each probability over the vertices
       * for a credal set given by its vertices).
       */
      const BayesNet< GUM_SCALAR >& maxBN() const;

      // the variables of the credal network are those of srcBN()

      /// the number of variables
      Size size() const;

      /// the node ids of the variables
      const NodeGraphPart& nodes() const;

      /// the names of the variables
      Set< std::string > names() const;

      /// the variable of node id
      /** @throw NotFound if id is not a node of the credal network */
      const DiscreteVariable& variable(NodeId id) const;

      /// the variable named name
      /** @throw NotFound if no variable is named name */
      const DiscreteVariable& variable(std::string_view name) const;

      /// the node id of the variable named name
      /** @throw NotFound if no variable is named name */
      NodeId idFromName(std::string_view name) const;

      /// whether id is a node of the credal network
      bool exists(NodeId id) const;

      /// whether a variable is named name
      bool exists(std::string_view name) const;

      /**
       * @return Returns a constant reference to the credal sets of the nodes of srcBN(): for each
       * node, for each configuration of its parents, the vertices of its credal set. No vertex if
       * its intervals contain no distribution (for instance a credal set never given):
       * checkCredalSets() raises an exception in this case.
       */
      const NodeProperty< std::vector< std::vector< std::vector< GUM_SCALAR > > > >&
          srcCredalSets() const;

      /**
       * How the credal set of a row of the CPT of a node of srcBN() was given.
       * @throw NotFound if id is not a node of the credal network
       * @throw OutOfBounds if entry is not a row of its CPT
       */
      CredalSetSpecification credalSetSpecification(NodeId id, Idx entry) const;

      /// credalSetSpecification() for a node given by its name
      /** @throw NotFound if no variable is named name */
      CredalSetSpecification credalSetSpecification(std::string_view name, Idx entry) const;

      /// credalSetSpecification() for the row of an instantiation of the CPT (its value for the
      /// node does not matter)
      /** @throw OperationNotAllowed if the variables of ins are not those of the CPT */
      CredalSetSpecification credalSetSpecification(NodeId id, Instantiation ins) const;

      /// credalSetSpecification() for a node given by its name and an instantiation of its CPT
      CredalSetSpecification credalSetSpecification(std::string_view name, Instantiation ins) const;

      /**
       * The linear constraints given by setLinearConstraints() for a row of the CPT of a node.
       * @throw NotFound if id is not a node of the credal network
       * @throw OutOfBounds if entry is not a row of its CPT
       * @throw OperationNotAllowed if this credal set was not given by linear constraints
       */
      const LinearConstraints& linearConstraints(NodeId id, Idx entry) const;

      /// linearConstraints() for a node given by its name
      /** @throw NotFound if no variable is named name */
      const LinearConstraints& linearConstraints(std::string_view name, Idx entry) const;

      /// linearConstraints() for the row of an instantiation of the CPT (its value for the node
      /// does not matter)
      /** @throw OperationNotAllowed if the variables of ins are not those of the CPT */
      const LinearConstraints& linearConstraints(NodeId id, Instantiation ins) const;

      /// linearConstraints() for a node given by its name and an instantiation of its CPT
      const LinearConstraints& linearConstraints(std::string_view name, Instantiation ins) const;

      /**
       * linearConstraints() written with the labels of the variable, one string per constraint,
       * e.g. "2 * P(low) <= P(mid)" or "0.1 <= P(low) <= 0.5" (two rows bounding the same
       * expression): the syntax of the text constraints of setLinearConstraints in pyAgrum.
       * @throw NotFound if id is not a node of the credal network
       * @throw OutOfBounds if entry is not a row of its CPT
       * @throw OperationNotAllowed if this credal set was not given by linear constraints
       */
      std::vector< std::string > linearConstraintsToString(NodeId id, Idx entry) const;

      /// linearConstraintsToString() for a node given by its name
      /** @throw NotFound if no variable is named name */
      std::vector< std::string > linearConstraintsToString(std::string_view name, Idx entry) const;

      /// linearConstraintsToString() for the row of an instantiation of the CPT (its value for the
      /// node does not matter)
      /** @throw OperationNotAllowed if the variables of ins are not those of the CPT */
      std::vector< std::string > linearConstraintsToString(NodeId id, Instantiation ins) const;

      /// linearConstraintsToString() for a node given by its name and an instantiation of its CPT
      std::vector< std::string > linearConstraintsToString(std::string_view name,
                                                           Instantiation    ins) const;

      /**
       * @param id The constant reference to the chosen NodeId
       * @return Returns the type of the chosen node in the ( up-to-date )
       * CredalNet
       * in  _src_bn_.
       */
      NodeType nodeType(const NodeId& id) const;

      /**
       * @brief nodeType() for a node given by its name
       * @throw NotFound if no variable is named \c name
       */
      NodeType nodeType(std::string_view name) const;

      /**
       * @return Returns a constant reference to the lowest perturbation of the
       * BayesNet provided as input for this CredalNet.
       */
      const GUM_SCALAR& perturbationMin() const;

      /**
       * @return Returns a constant reference to the highest perturbation of the
       * BayesNet provided as input for this CredalNet.
       */
      const GUM_SCALAR& perturbationMax() const;

      /**
       * @return Returns a constant reference to the average perturbation of the
       * BayesNet provided as input for this CredalNet.
       */
      const GUM_SCALAR& perturbationMean() const;

      /**
       * @return Returns \c TRUE if this CredalNet is separately and interval
       * specified, \c FALSE otherwise.
       */
      bool isSeparatelySpecified() const;

      /**
       * Checks that every credal set contains a probability distribution: the credal sets given by
       * intervals get their vertices when needed, those whose intervals are inconsistent have none.
       * Called by the construction of an inference.
       * @throw CPTError if a lower bound is greater than its upper bound
       * @throw InvalidArgument if the intervals of a credal set contain no probability distribution
       */
      void checkCredalSets() const;

      /**
       * @return Returns \c TRUE if computeBinaryCPTMinMax() has been called.
       *
       * @deprecated deprecated after 3.5.1: CNLoopyPropagation computes the bounds of the binary
       * nodes itself
       */
      [[deprecated("hasComputedBinaryCPTMinMax is deprecated after 3.5.1, CNLoopyPropagation "
                   "computes the bounds of the binary nodes itself")]] bool
          hasComputedBinaryCPTMinMax() const;

      /// @deprecated deprecated after 3.5.1: use srcBN
      [[deprecated(
          "src_bn is deprecated after 3.5.1, use srcBN instead")]] const BayesNet< GUM_SCALAR >&
          src_bn() const;

      /// srcBN(): the binarization is internal to CNGL2U
      /// @deprecated deprecated after 3.5.1: use srcBN
      [[deprecated("current_bn is deprecated after 3.5.1, use srcBN instead (the binarization is "
                   "internal to CNGL2U)")]] const BayesNet< GUM_SCALAR >&
          current_bn() const;

      /// srcCredalSets(): the binarization is internal to CNGL2U
      /// @deprecated deprecated after 3.5.1: use srcCredalSets
      [[deprecated(
          "credalNet_currentCpt is deprecated after 3.5.1, use srcCredalSets instead (the "
          "binarization is internal to CNGL2U)")]] const NodeProperty< std::
                                                                           vector< std::vector<
                                                                               std::vector<
                                                                                   GUM_SCALAR > > > >&
          credalNet_currentCpt() const;

      /// @deprecated deprecated after 3.5.1: use srcCredalSets
      [[deprecated(
          "credalNet_srcCpt is deprecated after 3.5.1, use srcCredalSets "
          "instead")]] const NodeProperty< std::
                                               vector< std::vector< std::vector< GUM_SCALAR > > > >&
          credalNet_srcCpt() const;

      /// the lower probabilities stored by computeBinaryCPTMinMax()
      /// @deprecated deprecated after 3.5.1: CNLoopyPropagation computes these bounds itself
      [[deprecated(
          "get_binaryCPT_min is deprecated after 3.5.1, CNLoopyPropagation computes the "
          "bounds of the binary nodes itself")]] const std::vector< std::vector< GUM_SCALAR > >&
          get_binaryCPT_min() const;

      /// the upper probabilities stored by computeBinaryCPTMinMax()
      /// @deprecated deprecated after 3.5.1: CNLoopyPropagation computes these bounds itself
      [[deprecated(
          "get_binaryCPT_max is deprecated after 3.5.1, CNLoopyPropagation computes the "
          "bounds of the binary nodes itself")]] const std::vector< std::vector< GUM_SCALAR > >&
          get_binaryCPT_max() const;

      /// @deprecated deprecated after 3.5.1: use setAllVertices
      [[deprecated("setCPTs is deprecated after 3.5.1, use setAllVertices instead")]] void
          setCPTs(const NodeId&                                                  id,
                  const std::vector< std::vector< std::vector< GUM_SCALAR > > >& cpt);

      /// @deprecated deprecated after 3.5.1: use setVertices
      [[deprecated("setCPT is deprecated after 3.5.1, use setVertices instead")]] void
          setCPT(const NodeId&                                   id,
                 const Size&                                     entry,
                 const std::vector< std::vector< GUM_SCALAR > >& cpt);

      /// @deprecated deprecated after 3.5.1: use setVertices
      [[deprecated("setCPT is deprecated after 3.5.1, use setVertices instead")]] void
          setCPT(const NodeId&                                   id,
                 Instantiation                                   ins,
                 const std::vector< std::vector< GUM_SCALAR > >& cpt);

      /// @deprecated deprecated after 3.5.1: use setAllIntervals
      [[deprecated("fillConstraints is deprecated after 3.5.1, use setAllIntervals instead")]] void
          fillConstraints(const NodeId&                    id,
                          const std::vector< GUM_SCALAR >& lower,
                          const std::vector< GUM_SCALAR >& upper);

      /// @deprecated deprecated after 3.5.1: use setAllIntervals
      [[deprecated("fillConstraints is deprecated after 3.5.1, use setAllIntervals instead")]] void
          fillConstraints(std::string_view                 name,
                          const std::vector< GUM_SCALAR >& lower,
                          const std::vector< GUM_SCALAR >& upper);

      /// @deprecated deprecated after 3.5.1: use setInterval
      [[deprecated("fillConstraint is deprecated after 3.5.1, use setInterval instead")]] void
          fillConstraint(const NodeId&                    id,
                         const Idx&                       entry,
                         const std::vector< GUM_SCALAR >& lower,
                         const std::vector< GUM_SCALAR >& upper);

      /// @deprecated deprecated after 3.5.1: use setInterval
      [[deprecated("fillConstraint is deprecated after 3.5.1, use setInterval instead")]] void
          fillConstraint(const NodeId&                    id,
                         Instantiation                    ins,
                         const std::vector< GUM_SCALAR >& lower,
                         const std::vector< GUM_SCALAR >& upper);

      /// @deprecated deprecated after 3.5.1: use setInterval
      [[deprecated("fillConstraint is deprecated after 3.5.1, use setInterval instead")]] void
          fillConstraint(std::string_view                 name,
                         const Idx&                       entry,
                         const std::vector< GUM_SCALAR >& lower,
                         const std::vector< GUM_SCALAR >& upper);

      /// @deprecated deprecated after 3.5.1: use setInterval
      [[deprecated("fillConstraint is deprecated after 3.5.1, use setInterval instead")]] void
          fillConstraint(std::string_view                 name,
                         Instantiation                    ins,
                         const std::vector< GUM_SCALAR >& lower,
                         const std::vector< GUM_SCALAR >& upper);

      /// @deprecated deprecated after 3.5.1: use cptInstantiation
      [[deprecated("instantiation is deprecated after 3.5.1, use cptInstantiation instead")]]
      Instantiation instantiation(const NodeId& id);

      /// @deprecated deprecated after 3.5.1: use contaminate
      [[deprecated("bnToCredal is deprecated after 3.5.1, use contaminate instead")]] void
          bnToCredal(GUM_SCALAR beta, bool oneNet, bool keepZeroes);

      /// @deprecated deprecated after 3.5.1: use contaminate
      [[deprecated("bnToCredal is deprecated after 3.5.1, use contaminate instead")]] void
          bnToCredal(GUM_SCALAR beta, bool oneNet);

      /// checkCredalSets()
      /// @deprecated deprecated after 3.5.1: the vertices are computed when they are needed
      [[deprecated("intervalToCredal is deprecated after 3.5.1, the vertices are computed when "
                   "they are needed")]] void
          intervalToCredal();

      /// @deprecated deprecated after 3.5.1: use learnImpreciseDirichletModel
      [[deprecated("idmLearning is deprecated after 3.5.1, use learnImpreciseDirichletModel "
                   "instead")]] void
          idmLearning(const Idx s = 0, const bool keepZeroes = false);

      /// does nothing: the binarization is internal to CNGL2U
      /// @deprecated deprecated after 3.5.1: CNGL2U binarizes the credal net itself
      [[deprecated("approximatedBinarization is deprecated after 3.5.1 and does nothing, "
                   "CNGL2U binarizes the credal net itself")]] void
          approximatedBinarization();

      /// nodeType(): the binarization is internal to CNGL2U
      /// @deprecated deprecated after 3.5.1: use nodeType
      [[deprecated("currentNodeType is deprecated after 3.5.1, use nodeType instead (the "
                   "binarization is internal to CNGL2U)")]]
      NodeType currentNodeType(const NodeId& id) const;

      /// @deprecated deprecated after 3.5.1: use perturbationMin
      [[deprecated("epsilonMin is deprecated after 3.5.1, use perturbationMin instead")]]
      const GUM_SCALAR& epsilonMin() const;

      /// @deprecated deprecated after 3.5.1: use perturbationMax
      [[deprecated("epsilonMax is deprecated after 3.5.1, use perturbationMax instead")]]
      const GUM_SCALAR& epsilonMax() const;

      /// @deprecated deprecated after 3.5.1: use perturbationMean
      [[deprecated("epsilonMean is deprecated after 3.5.1, use perturbationMean instead")]]
      const GUM_SCALAR& epsilonMean() const;

      // PH const std::vector< std::vector< NodeId > > & var_bits() const;

      /// @}

      protected:

      private:
      /// restores the CPTs of srcBN() and the perturbations
      friend class GumCNReader< GUM_SCALAR >;

      /** @brief The lowest perturbation of the BayesNet provided as input for
       * this
       * CredalNet. */
      GUM_SCALAR _epsilonMin_;
      /** @brief The highest perturbation of the BayesNet provided as input for
       * this
       * CredalNet. */
      GUM_SCALAR _epsilonMax_;
      /** @brief The average perturbation of the BayesNet provided as input for
       * this
       * CredalNet. */
      GUM_SCALAR _epsilonMoy_;

      /** @brief Value under which a decimal number is considered to be zero
       * when
       * computing redundant vertices. */
      GUM_SCALAR _epsRedund_;   // core.epsilonStandard (1e-6 by default), read at construction

      // the vertices of the credal sets given by intervals are computed on demand
      // (_ensureVertices_): the members they change are mutable

      /** @brief \c TRUE if this CredalNet is separately and interval specified,
       * \c
       * FALSE otherwise. */
      mutable bool _separatelySpecified_;

      /// false when a credal set may have no vertices yet or the node types may be out of date
      mutable bool _verticesUpToDate_;

      /// how each credal set was given, and its linear constraints if it was given by them
      struct _RowSpecification_ {
        CredalSetSpecification kind = CredalSetSpecification::Intervals;
        LinearConstraints      constraints;
      };

      /// the specifications of the rows of the nodes of srcBN() (Intervals if absent)
      NodeProperty< std::vector< _RowSpecification_ > > _specifications_;

      /** @brief Original BayesNet (used as a DAG). Is never modified. */
      BayesNet< GUM_SCALAR > _src_bn_;

      /** @brief BayesNet used to store lower probabilities. */
      BayesNet< GUM_SCALAR > _src_bn_min_;
      /** @brief BayesNet used to store upper probabilities. */
      BayesNet< GUM_SCALAR > _src_bn_max_;

      /** @brief This CredalNet original CPTs. */
      mutable NodeProperty< std::vector< std::vector< std::vector< GUM_SCALAR > > > >
          _credalNet_src_cpt_;

      /** @brief The NodeType of each node from the ORIGINAL network. */
      mutable NodeProperty< NodeType > _original_nodeType_;
      /** @brief Used by L2U, to know if lower and upper probabilities over the
       * second modality has been stored in order to speed-up the algorithm. */
      bool _hasComputedBinaryCPTMinMax_;
      /**
       * @brief Used with binary networks to speed-up L2U inference. Store the
       * lower
       * probabilities of each node X over the "true" modality, i.e. \f$
       * \underline{p}(X = 1 \mid pa(X) = j) \f$.
       */
      typename std::vector< std::vector< GUM_SCALAR > > _binCptMin_;

      /**
       * @brief Used with binary networks to speed-up L2U inference. Store the
       * upper
       * probabilities of each node X over the "true" modality, i.e. \f$
       * \overline{p}(X = 1 \mid pa(X) = j) \f$.
       */
      typename std::vector< std::vector< GUM_SCALAR > > _binCptMax_;

      /** @brief %Set the NodeType of each node */
      void _sort_varType_() const;

      /// @throw SizeError, CPTError if vertices are not distributions over the variable id
      void _checkVertices_(const NodeId&                                   id,
                           Idx                                             entry,
                           const std::vector< std::vector< GUM_SCALAR > >& vertices) const;

      /// bounds clamped in [0, 1] (the same credal set)
      /// @throw InvalidArgument if a bound is NaN
      std::vector< GUM_SCALAR > _boundsInUnitInterval_(const NodeId&             id,
                                                       std::vector< GUM_SCALAR > bounds) const;

      /// the credal sets or the graph changed: the vertices may be missing
      void _credalSetsChanged_();

      /// computes the missing vertices (rows given by intervals) and the node types if needed
      void _ensureVertices_() const;

      /// the vertices of the credal set given by the intervals [lower, upper] of a row of node id
      std::vector< std::vector< GUM_SCALAR > >
          _verticesOfIntervals_(const NodeId&                    id,
                                Idx                              entry,
                                const std::vector< GUM_SCALAR >& lower,
                                const std::vector< GUM_SCALAR >& upper) const;

      /// the index of the row of the CPT of node id given by ins (its value for id does not matter)
      /// @throw OperationNotAllowed if the variables of ins are not those of the CPT
      Idx _entryOf_(const NodeId& id, Instantiation ins) const;

      /// the specification of each row of node id (one entry per row of its CPT)
      std::vector< _RowSpecification_ >& _specificationsOf_(const NodeId& id);

      /// the number of rows of the CPT of node id
      Size _nbrRows_(NodeId id) const;

      /// @throw OutOfBounds if entry is not a row of the CPT of node id
      void _checkEntry_(NodeId id, Idx entry) const;

      /// the specification of a row
      /// @throw NotFound, OutOfBounds
      const _RowSpecification_& _specificationOf_(NodeId id, Idx entry) const;

      /// fills _binCptMin_ and _binCptMax_ if srcBN() is binary (deprecated computeBinaryCPTMinMax)
      void _computeBinaryCPTMinMax_();

      /// the credal network whose bounds are bounds(p) for each probability p of the CPTs of bn
      static CredalNet< GUM_SCALAR > _fromBNBounds_(
          const BayesNet< GUM_SCALAR >&                                           bn,
          const std::function< std::pair< GUM_SCALAR, GUM_SCALAR >(GUM_SCALAR) >& bounds);

      /**
       * Computes the vertices of each credal set according to their interval
       *definition (does not use lrs). Only works with credal sets defined such
       *that
       *when one modality reach it's upper probability, all others are at their
       *lowest.
       *
       * Called by contaminate and learnImpreciseDirichletModel.
       */
      void _intervalToCredal_();

      /// the vertices of the credal sets of the node id (one entry per row of its CPT)
      std::vector< std::vector< std::vector< GUM_SCALAR > > >& _verticesOf_(const NodeId& id) const;

      /// writes the bounds of the credal set (id, entry) in minBN() and maxBN()
      /// @pre entry is a row of the CPT, lower and upper have one value per state
      void _writeInterval_(const NodeId&                    id,
                           const Idx&                       entry,
                           const std::vector< GUM_SCALAR >& lower,
                           const std::vector< GUM_SCALAR >& upper);

      /// minBN() and maxBN() get the envelope of the vertices of the credal set (id, entry)
      void _setEnvelope_(const NodeId&                                   id,
                         const Size&                                     entry,
                         const std::vector< std::vector< GUM_SCALAR > >& vertices);

      /// the vertices of the credal set of the node id given by A x <= b, Aeq x = beq
      std::vector< std::vector< GUM_SCALAR > >
          _verticesOfConstraints_(const NodeId&                                   id,
                                  const std::vector< std::vector< GUM_SCALAR > >& A,
                                  const std::vector< GUM_SCALAR >&                b,
                                  const std::vector< std::vector< GUM_SCALAR > >& Aeq,
                                  const std::vector< GUM_SCALAR >&                beq) const;

      /** @brief Initialize private constant variables after the Constructor has
       * been
       * called */
      void _initParams_();

      /** @brief Initialize private BayesNet variables after the Constructor has
       * been
       * called */
      void _initCNNets_(std::string_view src_min_num, std::string_view src_max_den);

      /// Reads bn from a bif, jgum or bgum file (chosen by the extension, case ignored)
      /// @throw InvalidArgument for another extension, FatalError if the file has errors
      static void _readBN_(BayesNet< GUM_SCALAR >& bn, std::string_view filename);

      /** @brief Initialize private BayesNet variables after the Constructor has
       * been
       * called */
      void _initCNNets_(const BayesNet< GUM_SCALAR >& src_min_num,
                        const BayesNet< GUM_SCALAR >& src_max_den);

      /// _src_bn_max_ gets the CPTs of bn, matched by the names of the variables with _src_bn_min_
      /// @throw InvalidArgument if the variables, their labels or their parents are not the same
      void _setMaxBN_(const BayesNet< GUM_SCALAR >& bn);
    };   // CredalNet


#ifndef GUM_NO_EXTERN_TEMPLATE_CLASS
    GUM_IGNORE_ATTRIBUTES_BEGIN
    extern template class GUM_PUBLIC_CN CredalNet< double >;
    GUM_IGNORE_ATTRIBUTES_END
#endif
  }   // namespace credal
}   // namespace gum

#include <agrum/CN/credalNet_tpl.h>

#endif   //  GUM_CREDAL_NET_H
