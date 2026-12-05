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


/** @file
 * @brief
 *
 * @author Santiago CORTIJO and Pierre-Henri WUILLEMIN(_at_LIP6)
 *
 * Constructor
 * @code
 *  gum::learning::BNDatabaseGenerator< float > dbgen(bn);
 * @endcode
 *    (being "bn" a BayesNet<GUM_SCALAR>)
 *
 * CSV Generation:
 * @code
 *  std::string                        csvFileName="foo.csv"
 *  gum::Size                          nbSamples = 100;
 *  bool                               useLabels = false;
 *  bool                               append = false;
 *  std::string                        csvSeparator(",");
 *  gum::learning::BNDatabaseGenerator< float > dbgen(bn);
 *  dbgen.drawSamples(nbSamples);
 *  dbgen.setRandomVarOrder();
 *  dbgen.toCSV(csvFileName, useLabels, append, csvSeparator);
 * @endcode
 *
 * CSV append:
 * @code
 *  std::string                        csvFileName="foo.csv"
 *  gum::Size                          nbSamples = 100;
 *  bool                               useLabels = false;
 *  bool                               append = true;
 *  std::string                        csvSeparator(":::");
 *  bool                               checkOnAppend = true;
 *  dbgen.drawSamples(nbSamples);
 *  dbgen.setVarOrderFromCSV(csv_file, csvSeparator);
 *  dbgen.toCSV(csv_file, useLabels, append, csvSeparator, checkOnAppend);
 * @endcode
 *
 * DatabaseVectInRam mdoe:
 * @code
 *  gum::learning::DatabaseVectInRAM database =
 *      dbgen.toDatabaseVectInRAM(useLabels);
 * @endcode
 *
 */

#ifndef GUM_BN_DATABASE_GENERATOR_H
#define GUM_BN_DATABASE_GENERATOR_H

#include <filesystem>
#include <fstream>
#include <string_view>

#include <agrum/base/core/progressNotification.h>
#include <agrum/base/database/databaseTable.h>
#include <agrum/BN/BayesNet.h>

namespace gum {

  namespace learning {
    template < GUM_Numeric GUM_SCALAR >
    class BNDatabaseGenerator: public ProgressNotifier {
      public:
      enum class DiscretizedLabelMode : char { INTERVAL, MEDIAN, RANDOM };

      // #######################################################################
      /// @name Constructors / Destructors
      // #######################################################################
      /// @{

      /// default constructor
      explicit BNDatabaseGenerator(const BayesNet< GUM_SCALAR >& bn);

      /// destructor
      ~BNDatabaseGenerator();

      /// @}

      // #######################################################################
      /// @name Accessors / Modifiers
      // #######################################################################
      /// @{


      /// generate and stock database, returns log2likelihood
      /// using ProgressNotifier as notification
      double drawSamples(Size nbSamples);

      /**
      Generate and stock the part of the database compatible with the evidence, returns
      log2likelihood using ProgressNotifier as notification.


      @warning nbSamples is not the number of generated samples but the size of the filtered
      database. It may happen that the evidence is very rare (or even impossible). In that case, the
      rejection sampling process may be very slow. It stops when the timeout is reached or when
      the number of consecutive rejected draws reaches the key sampling.maxConsecutiveRejections
      of gum::Configuration (read at the construction of the generator).

      @param nbSamples the size of the filtered database.
      @param evs the evidence.
      @param timeout the maximum time in seconds to wait for the generation of the samples. If
      the timeout is reached, the function returns the log2likelihood of the generated samples. If
      timeout=0, no timeout is watched.

      @throw IncompatibleEvidence if the evidence is proved incompatible with the model (before any
      draw), if the number of consecutive rejected draws reaches its maximum, or if the timeout is
      reached before any draw compatible with a non-empty evidence. The database is then not
      available.
      */
      double drawSamples(Size nbSamples, const gum::Instantiation& evs, int timeout = 300);

      /** set the behaviour of sampling for discretized variable to uniformly draw double value
       *
       * @warning: each call to toCSV or toDatabase that use labels will then generate different
       * values
       *
       * @warning: this is the default behaviour
       */
      void setDiscretizedLabelModeRandom();

      /// set the behaviour of sampling for discretized variable to deterministic select double
      /// median of intervalls
      void setDiscretizedLabelModeMedian();

      /// set the behaviour of sampling for discretized variable to select the label : "[min,max["
      void setDiscretizedLabelModeInterval();

      /// generates csv representing the generated database
      /// @throw InvalidArgument if csvSeparator is empty or contains an end of line
      void toCSV(std::string_view csvFileURL,
                 bool             useLabels     = true,
                 bool             append        = false,
                 std::string      csvSeparator  = ",",
                 bool             checkOnAppend = false) const;

      /// generates a DatabaseVectInRAM
      DatabaseTable toDatabaseTable(bool useLabels = true) const;

      /// generates database according to bn into a std::vector
      /// @warning: makes a copy of the whole database
      std::vector< std::vector< Idx > > database() const;

      Size samplesNbRows() const;
      Size samplesNbCols() const;

      Idx         samplesAt(Idx row, Idx col) const;
      std::string samplesLabelAt(Idx row, Idx col) const;

      /// change columns order
      void setVarOrder(const std::vector< Idx >& varOrder);

      /// change columns order using variable names
      void setVarOrder(const std::vector< std::string >& varOrder);

      /// change columns order according to (the header of) a csv file
      /// @throw InvalidArgument if csvSeparator is empty
      void setVarOrderFromCSV(std::string_view csvFileURL, std::string_view csvSeparator = ",");

      /// set columns in topoligical order
      void setTopologicalVarOrder();

      /// set columns in antiTopoligical order
      void setAntiTopologicalVarOrder();

      /// set columns in random order
      void setRandomVarOrder();

      /// returns variable order indexes
      std::vector< Idx > varOrder() const;

      /// returns variable order.
      std::vector< std::string > varOrderNames() const;

      /// returns log2Likelihood of generated samples
      double log2likelihood() const;

      /// return const ref to the Bayes Net
      const BayesNet< GUM_SCALAR >& bn(void);

      /// @}

      private:
      DiscretizedLabelMode _discretizedLabelMode_;
      /// Bayesian network
      const BayesNet< GUM_SCALAR >& _bn_;

      /// bijection nodes names
      Bijection< std::string, NodeId > _names2ids_;

      /// number of variables
      Size _nbVars_;

      /// maximum number of consecutive draws rejected by the evidence (read from the configuration)
      Size _maxConsecutiveRejections_;

      /// generated database
      std::vector< std::vector< Idx > > _database_;

      /// variable order in generated database
      std::vector< Idx > _varOrder_;

      /// whether drawSamples has been already called.
      bool _drawnSamples_ = false;

      /// log2Likelihood of generated samples
      double _log2likelihood_ = 0;

      /// return the final string for a label (taking into account the behavior for
      /// DiscretizedVariable) from a row
      std::string _label_(const std::vector< Idx >& row, const DiscreteVariable& v, Idx i) const;

      /// returns varOrder from a csv file
      std::vector< Idx > _varOrderFromCSV_(std::string_view csvFileURL,
                                           std::string_view csvSeparator = ",") const;

      /// returns varOrder from a csv file
      std::vector< Idx > _varOrderFromCSV_(std::ifstream&   csvFile,
                                           std::string_view csvSeparator = ",") const;

      // forbidden copies / moves
      BNDatabaseGenerator(const BNDatabaseGenerator&)            = delete;
      BNDatabaseGenerator(BNDatabaseGenerator&&)                 = delete;
      BNDatabaseGenerator& operator=(const BNDatabaseGenerator&) = delete;
      BNDatabaseGenerator& operator=(BNDatabaseGenerator&&)      = delete;
    };


#ifndef GUM_NO_EXTERN_TEMPLATE_CLASS
    GUM_IGNORE_ATTRIBUTES_BEGIN
    extern template class GUM_PUBLIC_BN BNDatabaseGenerator< double >;
    GUM_IGNORE_ATTRIBUTES_END
#endif

  } /* namespace learning */
} /* namespace gum */

#include <agrum/BN/database/BNDatabaseGenerator_tpl.h>
#endif /* BN_DATABASE_GENERTOR */
