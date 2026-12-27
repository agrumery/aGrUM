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
 * @brief The class representing a tabular database stored in RAM
 *
 * @author Christophe GONZALES(_at_AMU) and Pierre-Henri WUILLEMIN(_at_LIP6)
 */

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>

#include <agrum/base/core/configuration/configuration.h>
#include <agrum/base/database/databaseTable.h>

#include <agrum/base/core/utils_string.h>

#ifndef DOXYGEN_SHOULD_SKIP_THIS

/// include the inlined functions if necessary
#  ifdef GUM_NO_INLINE
#    include <agrum/base/database/databaseTable_inl.h>
#  endif /* GUM_NO_INLINE */

namespace gum::learning {

  // default constructor
  DatabaseTable::DatabaseTable(const typename DatabaseTable::MissingValType& missing_symbols,
                               const DBTranslatorSet&                        translators) :
      IDatabaseTable< DBTranslatedValue >(missing_symbols, std::vector< std::string >()),
      _translators_(translators) {
    if (translators.size()) {
      // set the variables names according to those of the translators
      std::vector< std::string > var_names(translators.size());
      for (std::size_t i = std::size_t(0), size = translators.size(); i < size; ++i) {
        var_names[i] = _translators_.translator(i).variable()->name();
      }
      setVariableNames(var_names, false);
    }

    GUM_CONSTRUCTOR(DatabaseTable);
  }

  // default constructor
  DatabaseTable::DatabaseTable(const DBTranslatorSet& translators) :
      IDatabaseTable< DBTranslatedValue >(std::vector< std::string >(),
                                          std::vector< std::string >()),
      _translators_(translators) {
    if (translators.size()) {
      // set the variables names according to those of the translators
      std::vector< std::string > var_names(translators.size());
      for (std::size_t i = std::size_t(0), size = translators.size(); i < size; ++i) {
        var_names[i] = _translators_.translator(i).variable()->name();
      }
      setVariableNames(var_names, false);
    }

    GUM_CONSTRUCTOR(DatabaseTable);
  }

  // virtual copy constructor
  DatabaseTable* DatabaseTable::clone() const { return new DatabaseTable(*this); }

  // copy operator
  DatabaseTable& DatabaseTable::operator=(const DatabaseTable& from) {
    if (this != &from) {
      IDatabaseTable< DBTranslatedValue >::operator=(from);
      _translators_  = from._translators_;
      _ignored_cols_ = from._ignored_cols_;
    }

    return *this;
  }

  // move constructor
  DatabaseTable& DatabaseTable::operator=(DatabaseTable&& from) noexcept {
    if (this != &from) {
      IDatabaseTable< DBTranslatedValue >::operator=(std::move(from));
      _translators_  = std::move(from._translators_);
      _ignored_cols_ = std::move(from._ignored_cols_);
    }

    return *this;
  }

  /// insert a new translator into the database
  std::size_t DatabaseTable::insertTranslator(const DBTranslator& translator,
                                              const std::size_t   input_column,
                                              const bool          unique_column) {
    // check that there is no ignored_column corresponding to column
    if (_ignored_cols_.exists(input_column))
      GUM_ERROR(OperationNotAllowed,
                "Column " << input_column << " is marked as being ignored. "
                          << "So it is forbidden to create a translator for that column.")

    // reserve some place for the new column in the records of the database
    const std::size_t new_size = this->nbVariables() + 1;

    // create the lambda for reserving some memory for the new column
    // and the one that undoes what it performed if some thread executing
    // it raised an exception
    auto reserve_lambda = [this, new_size](std::size_t begin, std::size_t end, std::size_t index) {
      for (std::size_t i = begin; i < end; ++i) {
        this->rows_[i].row().reserve(new_size);
      }
    };

    auto undo_reserve_lambda = [](std::size_t begin, std::size_t end, std::size_t index) {};

    // launch the threads executing the lambdas
    this->_threadProcessDatabase_(reserve_lambda, undo_reserve_lambda);

    // insert the translator into the translator set
    const std::size_t pos = _translators_.insertTranslator(translator, input_column, unique_column);

    // insert the name of the translator's variable to the set of variable names
    try {
      this->variable_names_.push_back(translator.variable()->name());
    } catch (...) {
      _translators_.eraseTranslator(pos);
      throw;
    }

    // if the databaseTable is not empty, fill the column of the database
    // corresponding to the translator with missing values
    if (!IDatabaseTable< DBTranslatedValue >::empty()) {
      const DBTranslatedValue missing = _translators_[pos].missingValue();

      // create the lambda for adding a new column filled wih a missing value
      auto fill_lambda = [this, missing](std::size_t begin, std::size_t end, std::size_t index) {
        std::size_t i = begin;
        try {
          for (; i < end; ++i) {
            this->rows_[i].row().push_back(missing);
          }
        } catch (...) {
          for (std::size_t j = begin; j < i; ++j) {
            this->rows_[j].row().pop_back();
          }
          throw;
        }
        // indicate that, now, all the rows contain missing values (at least the new column)
        for (i = begin; i < end; ++i) {
          this->has_row_missing_val_[i] = IsMissing::True;
        }
      };

      auto undo_fill_lambda = [this](std::size_t begin, std::size_t end, std::size_t index) {
        for (std::size_t i = begin; i < end; ++i) {
          auto& row = this->rows_[i].row();
          row.pop_back();

          // recompute whether the row contains a missing value
          bool has_missing_value = false;
          for (std::size_t j = 0, endj = row.size(); j < endj; ++j) {
            if (_translators_[j].isMissingValue(row[j])) {
              has_missing_value = true;
              break;
            }
          }
          this->has_row_missing_val_[i] = has_missing_value ? IsMissing::True : IsMissing::False;
        }
      };

      // launch the threads executing the lambdas
      this->_threadProcessDatabase_(fill_lambda, undo_fill_lambda);
    }

    return pos;
  }

  /// insert a new translator into the database
  std::size_t DatabaseTable::insertTranslator(const Variable&   var,
                                              const std::size_t input_column,
                                              const bool        unique_column) {
    // check that there is no ignored_column corresponding to column
    if (_ignored_cols_.exists(input_column))
      GUM_ERROR(OperationNotAllowed,
                "Column " << input_column << " is marked as being ignored. "
                          << "So it is forbidden to create a translator for that column.")

    // if the databaseTable is not empty, we should fill the column of the
    // database corresponding to the new translator with missing values. But, the
    // current method assumes that the list of missing values is empty. Hence, it
    // should raise an exception
    if (!IDatabaseTable< DBTranslatedValue >::empty()) {
      GUM_ERROR(MissingValueInDatabase,
                "inserting a new translator into a database creates a new column "
                    << "with missing values. However, you did not define any symbol for "
                    << "such values.")
    }

    // reserve some place for the new column in the records of the database
    const std::size_t new_size = this->nbVariables() + 1;

    // create the lambda for reserving some memory for the new column
    // and the one that undoes what it performed if some thread executing
    // it raised an exception
    auto reserve_lambda = [this, new_size](std::size_t begin, std::size_t end, std::size_t index) {
      for (std::size_t i = begin; i < end; ++i)
        this->rows_[i].row().reserve(new_size);
    };

    auto undo_reserve_lambda = [](std::size_t begin, std::size_t end, std::size_t index) {};

    // launch the threads executing the lambdas
    this->_threadProcessDatabase_(reserve_lambda, undo_reserve_lambda);

    // insert the translator into the translator set
    const std::size_t pos = _translators_.insertTranslator(var, input_column, unique_column);

    // insert the name of the translator's variable to the set of variable names
    try {
      this->variable_names_.push_back(var.name());
    } catch (...) {
      _translators_.eraseTranslator(pos);
      throw;
    }

    return pos;
  }

  /// insert a new translator into the database
  std::size_t DatabaseTable::insertTranslator(const Variable&                   var,
                                              const std::size_t                 input_column,
                                              const std::vector< std::string >& missing_symbols,
                                              const bool                        unique_column) {
    // check that there is no ignored_column corresponding to column
    if (_ignored_cols_.exists(input_column))
      GUM_ERROR(OperationNotAllowed,
                "Column " << input_column << " is marked as being ignored. "
                          << "So it is forbidden to create a translator for that column.")

    // reserve some place for the new column in the records of the database
    const std::size_t new_size = this->nbVariables() + 1;

    // create the lambda for reserving some memory for the new column
    // and the one that undoes what it performed if some thread executing
    // it raised an exception
    auto reserve_lambda
        = [this, new_size](std::size_t begin, std::size_t end, std::size_t index) -> void {
      for (std::size_t i = begin; i < end; ++i)
        this->rows_[i].row().reserve(new_size);
    };

    auto undo_reserve_lambda = [](std::size_t begin, std::size_t end, std::size_t index) -> void {};

    // launch the threads executing the lambdas
    this->_threadProcessDatabase_(reserve_lambda, undo_reserve_lambda);

    // insert the translator into the translator set
    const std::size_t pos
        = _translators_.insertTranslator(var, input_column, missing_symbols, unique_column);

    // insert the name of the translator's variable to the set of variable names
    try {
      this->variable_names_.push_back(var.name());
    } catch (...) {
      _translators_.eraseTranslator(pos);
      throw;
    }

    // if the databaseTable is not empty, fill the column of the database
    // corresponding to the translator with missing values
    if (!IDatabaseTable< DBTranslatedValue >::empty()) {
      const DBTranslatedValue missing = _translators_[pos].missingValue();

      // create the lambda for adding a new column filled wih a missing value
      auto fill_lambda
          = [this, missing](std::size_t begin, std::size_t end, std::size_t index) -> void {
        std::size_t i = begin;
        try {
          for (; i < end; ++i) {
            this->rows_[i].row().push_back(missing);
          }
        } catch (...) {
          for (std::size_t j = begin; j < i; ++j) {
            this->rows_[j].row().pop_back();
          }
          throw;
        }
        // indicate that, now, all the rows contain missing values (at least the new column)
        for (i = begin; i < end; ++i) {
          this->has_row_missing_val_[i] = IsMissing::True;
        }
      };

      auto undo_fill_lambda
          = [this](std::size_t begin, std::size_t end, std::size_t index) -> void {
        for (std::size_t i = begin; i < end; ++i) {
          auto& row = this->rows_[i].row();
          row.pop_back();

          // recompute whether the row contains a missing value
          bool has_missing_value = false;
          for (std::size_t j = 0, endj = row.size(); j < endj; ++j) {
            if (_translators_[j].isMissingValue(row[j])) {
              has_missing_value = true;
              break;
            }
          }
          this->has_row_missing_val_[i] = has_missing_value ? IsMissing::True : IsMissing::False;
        }
      };

      // launch the threads executing the lambdas
      this->_threadProcessDatabase_(fill_lambda, undo_fill_lambda);
    }

    return pos;
  }

  // erases the kth translator or all those parsing the kth column of
  // the input dataset
  void DatabaseTable::eraseTranslators(const std::size_t k, const bool k_is_input_col) {
    for (const auto kk: _getKthIndices_(k, k_is_input_col)) {
      // erase the translator of index kk and the corresponding variable
      // name. If there remains no more translator in the translator set,
      // rows_ should become empty
      this->variable_names_.erase(this->variable_names_.begin() + kk);
      if (this->variable_names_.empty()) {
        IDatabaseTable< DBTranslatedValue >::eraseAllRows();
      } else {
        const std::size_t nb_trans = _translators_.size();

        auto erase_lambda
            = [this, nb_trans, kk](std::size_t begin, std::size_t end, std::size_t index) -> void {
          for (std::size_t i = begin; i < end; ++i) {
            auto& row = this->rows_[i].row();
            if (this->_translators_.isMissingValue(row[kk], kk)) {
              bool has_missing_val = false;
              for (std::size_t j = std::size_t(0); j < nb_trans; ++j) {
                if ((j != kk) && this->_translators_.isMissingValue(row[j], j)) {
                  has_missing_val = true;
                  break;
                }
              }
              if (!has_missing_val) this->has_row_missing_val_[i] = IsMissing::False;
            }
            row.erase(row.begin() + kk);
          }
        };

        auto undo_erase_lambda
            = [](std::size_t begin, std::size_t end, std::size_t index) -> void {};

        // launch the threads executing the lambdas
        this->_threadProcessDatabase_(erase_lambda, undo_erase_lambda);
      }
      _translators_.eraseTranslator(kk);
    }
  }

  /// change the translator of a database column
  void DatabaseTable::changeTranslator(DBTranslator&     new_translator,
                                       const std::size_t k,
                                       const bool        k_is_input_col) {
    // get the index of the column in the database. If it is not found, indicate that
    // the substitution is impossible
    const auto db_k = _getKthIndices_(k, k_is_input_col);
    if (db_k.empty()) {
      GUM_ERROR(OutOfBounds, "the translator at position " << k << " cannot be found.");
    }
    const std::size_t kk = db_k[db_k.size() - 1];
    if (kk >= _translators_.size()) {
      GUM_ERROR(OutOfBounds, "the translator at position " << k << " cannot be found.");
    }


    // if the dataset does not contain any data, we can safely substitute the old translator
    // by the new one
    if (this->empty()) {
      // keep into account the name of the new translator
      this->variable_names_[kk] = new_translator.variable()->name();

      // substitute int the stransltor's set the old translator by the new one
      _translators_.changeTranslator(new_translator, kk);

      return;
    }

    // get the translator and check that it is not lossy: as, here, there are some data,
    // we cannot always ensure that there won't be some loss of information substituting
    // one translator by another
    DBTranslator& old_translator = _translators_[kk];
    if (!old_translator.isLossless()) {
      // for the moment, we consider that it is impossible to substitute lossy translators
      // because we may have already lost information that are necessary for the new
      // translator
      GUM_ERROR(OperationNotAllowed,
                "Lossy translators cannot yet be substituted by other translators");
    }

    const std::size_t nb_threads = this->nbProcessingThreads_();

    // how missing values will be translated
    std::pair< DBTranslatedValue, DBTranslatedValue > miss_mapping(old_translator.missingValue(),
                                                                   new_translator.missingValue());

    // Now, we should compute the mapping from the values and missing symbols of the old
    // translator to those of the new one.

    // a function translating the values of the old translator by the new one: the strings of a
    // discrete value are used only once per function (one function per thread)
    const std::size_t nb_old_values = old_translator.getValType() == DBTranslatedValueType::DISCRETE
                                        ? old_translator.domainSize()
                                        : std::size_t(0);
    const auto        retranslator  = [&old_translator, &new_translator, nb_old_values]() {
      return [&old_translator,
              &new_translator,
              known  = std::vector< bool >(nb_old_values, false),
              values = std::vector< DBTranslatedValue >(nb_old_values)](
                 const DBTranslatedValue& old_value) mutable -> DBTranslatedValue {
        const auto i = old_value.discr_val;
        if (i >= known.size())
          return new_translator.translate(old_translator.translateBack(old_value));
        if (!known[i]) {
          values[i] = new_translator.translate(old_translator.translateBack(old_value));
          known[i]  = true;
        }
        return values[i];
      };
    };

    // When the database already contains some data, we must ensure that we will be able to
    // substitute the old translator by the new one without loosing any information. Possible
    // loss of information may occur in the following cases:
    // 1/ if the set of missing symbols of the old translator is not a singleton and some of its
    //    missing symbols do not belong to the set of missing symbols of the new translator.
    //    In this case, the translation of this symbol by the new translator should either raise
    //    an exception because the new translator does not know how to handle it, or should
    //    produce a DBTranslatedValue if the new translator thinks this is an observed value.
    //    Now, the problem is that when observing a missing symbol in the database, we have no
    //    way to determine to which above case this should correspond. Hence the substitution
    //    cannot be made unambiguously.
    // 2/ if the set of (non-missing) values of the old translator is not included in the one
    //    of the new translator
    // If one of these cases occur, before performing the translation, we must parse the content
    // of the database: if case 1/ obtains and if the database contains some missing symbols,
    // then we cannot unambiguously substitute the old translator by the new one, hence an error.
    // If case 2/ obtains, we must check that all the observed values currently stored into the
    // database also belong to the set of values the new translator is capable of translating.
    if (!this->empty()) {
      // to test case 1, we first determine whether the dataset contains some
      // missing values
      bool has_missing_value = false;
      {
        std::vector< int > missing_values(nb_threads, 0);

        // a lambda to parse all the translated values for missing symbols
        auto get_lambda = [this, kk, &missing_values](std::size_t begin,
                                                      std::size_t end,
                                                      std::size_t index) -> void {
          for (std::size_t i = begin; i < end; ++i) {
            auto& row = this->rows_[i].row();
            if (this->_translators_.isMissingValue(row[kk], kk)) {
              missing_values[index] = 1;
              return;
            }
          }
        };

        auto undo_get_lambda = [](std::size_t begin, std::size_t end, std::size_t index) -> void {};

        // launch the threads executing the lambdas
        this->_threadProcessDatabase_(get_lambda, undo_get_lambda);

        // if has_missing_values has at least one value 1, there are missing values
        for (const auto x: missing_values) {
          if (x) {
            has_missing_value = true;
            break;
          }
        }
      }

      // test for case 1/
      const auto old_missing_symbols      = old_translator.missingSymbols();
      const auto new_missing_symbols      = new_translator.missingSymbols();
      const bool multiple_missing_symbols = old_missing_symbols.size() > 1;
      const bool old_miss_included = old_missing_symbols.isSubsetOrEqual(new_missing_symbols);
      if (has_missing_value && multiple_missing_symbols && !old_miss_included) {
        // here, we know that the the database contains missing values
        // and we cannot unambiguously perform the translator's substitution
        GUM_ERROR(OperationNotAllowed,
                  "it is impossible to substitute the translator because "
                  "the database contains some missing values that cannot be "
                  "substituted unambiguously");
      }

      // if the database contains some missing values, two cases can obtain:
      // a/ old_miss_included is true, in which case all the old missing values
      //    will be translated as missing values in the new translator.
      //    In this case, there is no translation problem.
      // b/ old_miss_included is false. In this case, we know that there is only
      //    one old missing symbol, which is not inluded in the set of missing
      //    symbols of the new translator. If we can translate its symbol as a
      //    "proper" value in the new translator, that's ok, otherwise we cannot
      //    perform the substitution.
      if (has_missing_value && !old_miss_included) {
        try {
          new_translator.translate(*(old_translator.missingSymbols().begin()));
        } catch (Exception const&) {
          GUM_ERROR(OperationNotAllowed,
                    "it is impossible to substitute the translator because "
                    "the database contains some missing values that cannot be "
                    "substituted");
        }
      }

      // compute the mapping of the missing symbol if this one does not corresponds
      // to a missing value in the new translator
      if (has_missing_value && !old_miss_included) {
        miss_mapping.second = new_translator.translate(*(old_translator.missingSymbols().begin()));
      }

      // test for case 2/ (if the set of (non-missing) values of the old translator is
      // not included in the one of the new translator)

      // now, parse the database and check that all the values contained in the
      // database can be translated
      std::vector< int > unmapped(nb_threads, 0);

      // a lambda to parse all the translated values
      auto check_lambda
          = [this, kk, &old_translator, &retranslator, &unmapped](std::size_t begin,
                                                                  std::size_t end,
                                                                  std::size_t index) -> void {
        const auto old_miss    = old_translator.missingValue().discr_val;
        auto       retranslate = retranslator();
        for (std::size_t i = begin; i < end; ++i) {
          const auto& row = this->rows_[i].row();
          if (row[kk].discr_val != old_miss) {
            try {
              retranslate(row[kk]);
            } catch (Exception const&) {
              // ok, here, the translation is impossible
              unmapped[index] = 1;
              return;
            }
          }
        }
      };

      auto undo_check_lambda = [](std::size_t begin, std::size_t end, std::size_t index) -> void {};

      // launch the threads executing the lambdas
      this->_threadProcessDatabase_(check_lambda, undo_check_lambda);

      // if unmapped has at least one value 1, there are values that we don't know how to
      // translate
      for (const auto x: unmapped) {
        if (x) {
          GUM_ERROR(OperationNotAllowed,
                    "The database contains some values that cannot be translated "
                    "using the new translator");
        }
      }
    }

    // here, we know that we can perform the translator's substitution, so
    // let's do it
    auto change_lambda
        = [this, kk, &old_translator, &retranslator, miss_mapping](std::size_t begin,
                                                                   std::size_t end,
                                                                   std::size_t index) -> void {
      const auto old_miss    = old_translator.missingValue().discr_val;
      auto       retranslate = retranslator();
      for (std::size_t i = begin; i < end; ++i) {
        auto& row = this->rows_[i].row();
        if (row[kk].discr_val == old_miss) {
          row[kk] = miss_mapping.second;
        } else {
          row[kk] = retranslate(row[kk]);
        }
      }
    };

    auto undo_change_lambda = [](std::size_t begin, std::size_t end, std::size_t index) -> void {};

    // launch the threads executing the lambdas
    this->_threadProcessDatabase_(change_lambda, undo_change_lambda);

    // keep into account the name of the new translator
    this->variable_names_[kk] = new_translator.variable()->name();

    // substitute int the stransltor's set the old translator by the new one
    _translators_.changeTranslator(new_translator, kk);
  }

  /// change the translator of a database column
  void DatabaseTable::changeTranslator(const Variable&                   var,
                                       const std::size_t                 k,
                                       const bool                        k_is_input_col,
                                       const std::vector< std::string >& missing_symbols,
                                       const bool                        editable_dictionary,
                                       const std::size_t                 max_dico_entries) {
    // get the appropriate set of missing symbols
    std::vector< std::string > missing;
    if (missing_symbols.empty()) {
      // try to get the missing symbols of the current translator
      const auto db_k = _getKthIndices_(k, k_is_input_col);
      if (db_k.empty()) {
        GUM_ERROR(OutOfBounds, "the translator at position " << k << " cannot be found.");
      }
      const std::size_t kk = db_k[db_k.size() - 1];
      if (kk >= _translators_.size()) {
        GUM_ERROR(OutOfBounds, "the translator at position " << k << " cannot be found.");
      }

      const auto& miss = _translators_[kk].missingSymbols();
      missing.reserve(miss.size());
      for (const auto& m: miss) {
        missing.push_back(m);
      }
    } else {
      missing = missing_symbols;
    }

    // create the DBTranslator corresponding to the parameters
    DBTranslator* new_translator
        = DBTranslators::create(var, missing, editable_dictionary, max_dico_entries);

    try {
      changeTranslator(*new_translator, k, k_is_input_col);
    } catch (...) {
      // remove from memory new_translator
      delete new_translator;
      throw;
    }

    // remove from memory new_translator
    delete new_translator;
  }

  // a RangeVariable for consecutive integers, else an IntegerVariable (values: sorted, distinct)
  static std::shared_ptr< DBTranslator >
      _inducedFromIntegers_(const Variable&                   var,
                            const std::vector< int >&         values,
                            const std::vector< std::string >& missing) {
    const auto range = static_cast< std::int64_t >(values.back()) - values.front() + 1;
    if (range == static_cast< std::int64_t >(values.size())) {
      const RangeVariable new_var(var.name(), var.description(), values.front(), values.back());
      return std::make_shared< DBTranslator4RangeVariable >(new_var, missing);
    }
    const IntegerVariable new_var(var.name(), var.description(), values);
    return std::make_shared< DBTranslator4IntegerVariable >(new_var, missing);
  }

  // integers, a few real numbers (at most max_numerical_size) or many: nullptr if the labels are
  // not all numbers or if they are not representable by such a variable
  static std::shared_ptr< DBTranslator >
      _inducedFromLabels_(const LabelizedVariable&          var,
                          const std::vector< std::string >& missing,
                          const std::size_t                 max_numerical_size) {
    if (var.domainSize() == 0) return nullptr;

    std::vector< double > values;
    bool                  only_int = true;
    for (const auto& label: var.labels()) {
      double x = 0.0;
      // a label with spaces (never read from a CSV file) is not the label of a numerical variable
      if (!DBCell::isReal(label) || label.find_first_of(" \t\r\n") != std::string::npos
          || !isNumericalWithResult(label, &x) || !std::isfinite(x))
        return nullptr;
      values.push_back(x == 0.0 ? 0.0 : x);   // no -0
      only_int = only_int && DBCell::isInteger(label);
    }
    std::ranges::sort(values);
    const auto duplicates = std::ranges::unique(values);
    values.erase(duplicates.begin(), duplicates.end());

    if (only_int) {
      // integers too large for an IntegerVariable stay labels
      if (values.front() < std::numeric_limits< int >::min()
          || values.back() > std::numeric_limits< int >::max())
        return nullptr;
      // "01" or "-0" are not the labels of such a variable: codes rather than integers
      const auto is_code
          = [](const std::string& label) { return label != std::to_string(std::stoi(label)); };
      if (std::ranges::any_of(var.labels(), is_code)) return nullptr;
      return _inducedFromIntegers_(var, std::vector< int >(values.begin(), values.end()), missing);
    }

    if (values.size() <= max_numerical_size) {
      const NumericalDiscreteVariable new_var(var.name(), var.description(), values);
      // the values that the labels of the variable do not distinguish stay labels
      const auto new_labels = new_var.labels();
      if (std::ranges::adjacent_find(new_labels) != new_labels.end()) return nullptr;
      return std::make_shared< DBTranslator4NumericalDiscreteVariable >(new_var, missing);
    }

    // a continuous value is stored as a float
    const auto fit_float = [](const double x) {
      return x == 0.0
          || (std::abs(x) >= std::numeric_limits< float >::min()
              && std::abs(x) <= std::numeric_limits< float >::max());
    };
    if (!std::ranges::all_of(values, fit_float)) return nullptr;
    const ContinuousVariable new_var(var.name(), var.description());
    return std::make_shared< DBTranslator4ContinuousVariable >(new_var, missing);
  }

  /// the translators whose types are induced from the content of the database
  std::vector< std::pair< Idx, std::shared_ptr< DBTranslator > > >
      DatabaseTable::inducedTranslators() const {
    std::vector< std::pair< Idx, std::shared_ptr< DBTranslator > > > induced;
    const auto max_numerical_size = static_cast< std::size_t >(
        gum::config().typed< std::int64_t >("learning", "discretizationThreshold"));

    for (Idx i = 0, size = _translators_.size(); i < size; ++i) {
      const auto&                      var     = *_translators_[i].variable();
      const auto&                      symbols = _translators_[i].missingSymbols();
      const std::vector< std::string > missing(symbols.begin(), symbols.end());

      std::shared_ptr< DBTranslator > translator;
      if (var.varType() == VarType::LABELIZED) {
        translator = _inducedFromLabels_(dynamic_cast< const LabelizedVariable& >(var),
                                         missing,
                                         max_numerical_size);
      } else if (var.varType() == VarType::INTEGER) {
        const auto& domain = dynamic_cast< const IntegerVariable& >(var).integerDomain();
        if (!domain.empty()) translator = _inducedFromIntegers_(var, domain, missing);
      }

      // the same type is not another translator
      if (translator != nullptr && translator->variable()->varType() != var.varType())
        induced.emplace_back(i, std::move(translator));
    }

    return induced;
  }

  /// returns the kth translator of the database
  const DBTranslator& DatabaseTable::translator(const std::size_t k,
                                                const bool        k_is_input_col) const {
    // find the position of the translator that we look for. This
    // is variable kk below
    const std::size_t nb_trans = _translators_.size();
    const std::size_t kk       = _getKthIndex_(k, k_is_input_col);

    // check if the translator exists
    if (nb_trans <= kk) {
      if (k_is_input_col) {
        GUM_ERROR(UndefinedElement,
                  "there is no translator in the database table that " << "parses Column " << k)
      } else {
        GUM_ERROR(UndefinedElement,
                  "the database has " << nb_trans << " translators, so Translator #" << k
                                      << " does not exist")
      }
    }

    return _translators_.translator(kk);
  }

  /// returns the kth variable of the database
  const Variable& DatabaseTable::variable(const std::size_t k, const bool k_is_input_col) const {
    // find the position of the translator that contains the variable.
    // This is variable kk below
    const std::size_t nb_trans = _translators_.size();
    const std::size_t kk       = _getKthIndex_(k, k_is_input_col);

    // check if the translator exists
    if (nb_trans <= kk) {
      if (k_is_input_col) {
        GUM_ERROR(UndefinedElement,
                  "there is no variable in the database table that " << "corresponds to Column "
                                                                     << k)
      } else {
        GUM_ERROR(UndefinedElement,
                  "the database has " << nb_trans << " variables, so Variable #" << k
                                      << " does not exist")
      }
    }

    return _translators_.variable(kk);
  }

  /// sets the names of the variables
  void DatabaseTable::setVariableNames(const std::vector< std::string >& names,
                                       const bool                        from_external_object) {
    const std::size_t size     = names.size();
    const std::size_t nb_trans = _translators_.size();
    if (!from_external_object) {
      if (nb_trans != size) {
        GUM_ERROR(SizeError,
                  "the number of variable's names (i.e., "
                      << size << ") does not correspond to the number of columns of the "
                      << "database table (i.e.," << nb_trans << ")")
      }

      // update the translator names
      for (std::size_t i = std::size_t(0); i < size; ++i) {
        _translators_.translator(i).setVariableName(names[i]);
      }
    } else {
      if (nb_trans && (_translators_.highestInputColumn() >= size)) {
        GUM_ERROR(SizeError,
                  "the names vector has " << size << " elements whereas it should have at least "
                                          << (_translators_.highestInputColumn() + 1)
                                          << "elements so that each translator is assigned a name")
      }

      // update the translator names
      for (std::size_t i = std::size_t(0); i < nb_trans; ++i) {
        _translators_.translator(i).setVariableName(names[_translators_.inputColumn(i)]);
      }
    }

    // update variable_names_ using the newly assigned translators names
    this->variable_names_.resize(nb_trans);
    for (std::size_t i = std::size_t(0); i < nb_trans; ++i) {
      this->variable_names_[i] = _translators_.variable(i).name();
    }
  }

  /** @brief indicates that we should ignore the kth column of the original
   * database when inserting new rows */
  void DatabaseTable::ignoreColumn(const std::size_t k, const bool k_is_input_col) {
    // indicate that the column will be forbidden. If the column is already
    // forbidden, do nothing. But if the column is assigned to a translator
    // that does not exist, raise an UndefinedElement exception
    const std::size_t nb_trans = _translators_.size();
    if (k_is_input_col) {
      if (_ignored_cols_.exists(k)) return;
      _ignored_cols_.insert(k);
    } else {
      if (k < nb_trans) {
        _ignored_cols_.insert(_translators_.inputColumn(k));
      } else {
        GUM_ERROR(UndefinedElement,
                  "It is impossible to ignore the column parsed by Translator #"
                      << k << "because there exist only " << nb_trans << " translators")
      }
    }

    // remove all the translators corresponding to k
    eraseTranslators(k, k_is_input_col);
  }

  /// returns  the set of ignored columns
  const typename DatabaseTable::template DBVector< std::size_t >
      DatabaseTable::ignoredColumns() const {
    const std::size_t nb_trans = _translators_.size();

    if (nb_trans == std::size_t(0)) { return DBVector< std::size_t >{std::size_t(0)}; }

    // get the columns handled by the translators, sorted by increasing order
    DBVector< std::size_t > cols(nb_trans);
    for (std::size_t i = std::size_t(0); i < nb_trans; ++i) {
      cols[i] = _translators_.inputColumn(i);
    }
    std::sort(cols.begin(), cols.end());

    // create a vector with all the possible input columns
    const std::size_t       highest = _translators_.highestInputColumn() + 1;
    DBVector< std::size_t > ignored_cols(highest);
    std::iota(ignored_cols.begin(), ignored_cols.end(), 0);

    // remove from ignored_cols the elements of cols
    for (std::size_t i = std::size_t(0), ii = highest - 1, k = std::size_t(0), kk = nb_trans - 1;
         i < highest;
         ++i, --ii) {
      if (cols[kk] == ii) {
        ignored_cols.erase(ignored_cols.begin() + ii);
        while ((k < nb_trans) && (cols[kk] == ii)) {
          --kk;
          ++k;
        }
        if (k == nb_trans) break;
      }
    }

    // add the column past the last translator
    ignored_cols.push_back(highest);

    return ignored_cols;
  }

  /// returns the set of columns parsed
  const typename DatabaseTable::template DBVector< std::size_t >
      DatabaseTable::inputColumns() const {
    const std::size_t nb_trans = _translators_.size();
    if (nb_trans == std::size_t(0)) { return DBVector< std::size_t >(); }

    DBVector< std::size_t > input_cols(nb_trans);
    for (std::size_t i = std::size_t(0); i < nb_trans; ++i) {
      input_cols[i] = _translators_.inputColumn(i);
    }
    return input_cols;
  }

  /// returns the domain size of the kth variable
  std::size_t DatabaseTable::domainSize(const std::size_t k, const bool k_is_input_col) const {
    // find the position kk of the translator that contains the variable
    const std::size_t nb_trans = _translators_.size();
    const std::size_t kk       = _getKthIndex_(k, k_is_input_col);

    // check if the translator exists
    if (nb_trans <= kk) {
      if (k_is_input_col) {
        GUM_ERROR(UndefinedElement,
                  "there is no variable in the database table that " << "corresponds to Column "
                                                                     << k)
      } else {
        GUM_ERROR(UndefinedElement,
                  "the database has " << nb_trans << " variables, so Variable #" << k
                                      << " does not exist")
      }
    }

    return _translators_.domainSize(kk);
  }

  // indicates whether a reordering is needed to make the kth
  // translator sorted by lexicographical order
  bool DatabaseTable::needsReordering(const std::size_t k, const bool k_is_input_col) const {
    // find the position kk of the translator that contains the variable
    const std::size_t nb_trans = _translators_.size();
    const std::size_t kk       = _getKthIndex_(k, k_is_input_col);

    // check if the translator exists
    if (nb_trans <= kk) {
      if (k_is_input_col) {
        GUM_ERROR(UndefinedElement,
                  "there is no translator in the database table that " << "parses Column " << k)
      } else {
        GUM_ERROR(UndefinedElement,
                  "the database has " << nb_trans << " translators, so Translator #" << k
                                      << " does not exist")
      }
    }

    return _translators_.needsReordering(kk);
  }

  // performs a reordering of the kth translator or of the first
  // translator corresponding to the kth column of the input database
  void DatabaseTable::reorder(const std::size_t k, const bool k_is_input_col) {
    // find the position kk of the translator that contains the variable
    const std::size_t nb_trans = _translators_.size();
    const std::size_t kk       = _getKthIndex_(k, k_is_input_col);

    // check if the translator exists
    if (nb_trans <= kk) {
      if (k_is_input_col) {
        GUM_ERROR(UndefinedElement,
                  "there is no translator in the database table that " << "parses Column " << k)
      } else {
        GUM_ERROR(UndefinedElement,
                  "the database has " << nb_trans << " translators, so Translator #" << k
                                      << " does not exist")
      }
    }

    // if the translator is not designed for a discrete variable, there
    // is no reordering to apply
    if (_translators_.translator(kk).getValType() != DBTranslatedValueType::DISCRETE) return;

    // get the translation to perform
    auto updates = _translators_.reorder(kk);
    if (updates.empty()) return;

    std::size_t                size = updates.size();
    std::vector< std::size_t > new_values(size);
    for (const auto& update: updates) {
      if (update.first >= size) {
        size = update.first + 1;
        new_values.resize(size);
      }
      new_values[update.first] = update.second;
    }

    // apply the translations
    auto newtrans_lambda
        = [this, kk, &new_values](std::size_t begin, std::size_t end, std::size_t index) -> void {
      for (std::size_t i = begin; i < end; ++i) {
        auto& elt = this->rows_[i][kk].discr_val;
        if (elt != std::numeric_limits< std::size_t >::max()) elt = new_values[elt];
      }
    };

    auto undo_newtrans_lambda
        = [](std::size_t begin, std::size_t end, std::size_t index) -> void {};

    // launch the threads executing the lambdas
    this->_threadProcessDatabase_(newtrans_lambda, undo_newtrans_lambda);
  }

  /// insert a new row at the end of the database
  void DatabaseTable::insertRow(const std::vector< std::string >& new_row) {
    // check that the row can be fully translated, i.e., it contains enough
    // columns to be translated
    const std::size_t row_size = new_row.size();
    if (row_size == std::size_t(0)) return;

    if (_translators_.highestInputColumn() >= row_size) {
      GUM_ERROR(SizeError,
                "the row #" << 1 + size() << " has " << row_size
                            << " columns whereas the database requires at least "
                            << (_translators_.highestInputColumn() + 1) << " columns")
    }

    // convert the new_row into a row of DBTranslatedValue
    const std::size_t        nb_trans = _translators_.size();
    Row< DBTranslatedValue > dbrow;
    dbrow.reserve(nb_trans);
    bool has_missing_val = false;
    for (std::size_t i = std::size_t(0); i < nb_trans; ++i) {
      const DBTranslatedValue new_val(_translators_.translate(new_row, i));
      if (_translators_.isMissingValue(new_val, i)) has_missing_val = true;
      dbrow.pushBack(std::move(new_val));
    }

    this->insertRow(std::move(dbrow), has_missing_val ? IsMissing::True : IsMissing::False);
  }

  /// insert a set of new rows, given by columns, at the end of the database
  void DatabaseTable::insertColumns(const std::vector< DBColumn >& columns) {
    const std::size_t nb_trans = _translators_.size();
    if (columns.empty() || nb_trans == 0) return;

    if (_translators_.highestInputColumn() >= columns.size()) {
      GUM_ERROR(SizeError,
                "there are " << columns.size() << " columns whereas the database requires at least "
                             << (_translators_.highestInputColumn() + 1) << " columns")
    }

    const std::size_t nb_new_rows = columns[0].nbRows();
    for (const auto& column: columns) {
      if (column.nbRows() != nb_new_rows)
        GUM_ERROR(SizeError, "all the columns do not have the same number of rows")
    }

    // translate each label once
    std::vector< std::vector< std::pair< DBTranslatedValue, bool > > > translations(nb_trans);
    for (std::size_t k = 0; k < nb_trans; ++k) {
      const auto& labels     = columns[_translators_.inputColumn(k)].labels;
      auto&       translator = _translators_[k];
      translations[k].reserve(labels.size());
      for (const auto& label: labels) {
        const auto value = translator.translate(label);
        translations[k].emplace_back(value, translator.isMissingValue(value));
      }
    }

    // fill the rows
    Matrix< DBTranslatedValue > new_rows;
    DBVector< IsMissing >       has_missing_val;
    new_rows.reserve(nb_new_rows);
    has_missing_val.reserve(nb_new_rows);
    for (std::size_t i = 0; i < nb_new_rows; ++i) {
      Row< DBTranslatedValue > row(nb_trans);
      bool                     missing = false;
      for (std::size_t k = 0; k < nb_trans; ++k) {
        const auto& column = columns[_translators_.inputColumn(k)];
        if (column.hasNumbers()) {
          const double number     = column.numbers[i];
          const bool   is_missing = std::isnan(number);
          row[k]                  = is_missing ? _translators_[k].missingValue()
                                               : _translators_[k].translateNumber(number);
          missing = missing || is_missing || _translators_[k].isMissingValue(row[k]);
          continue;
        }

        const auto code = column.codes[i];
        if (code < 0) {
          row[k]  = _translators_[k].missingValue();
          missing = true;
        } else if (static_cast< std::size_t >(code) < translations[k].size()) {
          const auto& [value, is_missing] = translations[k][code];
          row[k]                          = value;
          missing                         = missing || is_missing;
        } else {
          GUM_ERROR(OutOfBounds,
                    "code " << code << " in a column that has only " << translations[k].size()
                            << " labels")
        }
      }
      new_rows.push_back(std::move(row));
      has_missing_val.push_back(missing ? IsMissing::True : IsMissing::False);
    }

    // the values come from the translators: no need to check their compatibility
    IDatabaseTable< DBTranslatedValue >::insertRows(std::move(new_rows), has_missing_val);
  }

  /** @brief check that a row's values are compatible with those of the
   * translators' variables */
  bool DatabaseTable::_isRowCompatible_(
      const typename DatabaseTable::template Row< DBTranslatedValue >& row) const {
    // check that the size of the row corresponds to that of the translators
    const std::size_t row_size = row.size();
    if (row_size != _translators_.size()) return false;

    const auto& translators = _translators_.translators();
    for (std::size_t i = std::size_t(0); i < row_size; ++i) {
      switch (translators[i]->getValType()) {
        case DBTranslatedValueType::DISCRETE :
          if ((row[i].discr_val >= translators[i]->domainSize())
              && (row[i].discr_val != std::numeric_limits< std::size_t >::max()))
            return false;
          break;

        case DBTranslatedValueType::CONTINUOUS : {
          const IContinuousVariable& var
              = static_cast< const IContinuousVariable& >(*(translators[i]->variable()));
          if (((var.lowerBoundAsDouble() > (double)row[i].cont_val)
               || (var.upperBoundAsDouble() < (double)row[i].cont_val))
              && (row[i].cont_val != std::numeric_limits< float >::max()))
            return false;
          break;
        }

        default : GUM_ERROR(NotImplementedYet, "Translated value type not supported yet")
      }
    }

    return true;
  }

  // insert a new DBRow of DBCells at the end of the database
  void DatabaseTable::insertRow(const typename DatabaseTable::template Row< DBCell >& new_row) {
    GUM_ERROR(NotImplementedYet, "not implemented yet")
  }

  // insert a new DBRow of DBCells at the end of the database
  void DatabaseTable::insertRow(typename DatabaseTable::template Row< DBCell >&& new_row) {
    GUM_ERROR(NotImplementedYet, "not implemented yet")
  }

  /// insert a set of new DBRows at the end of the database
  void DatabaseTable::insertRows(
      typename DatabaseTable::template Matrix< DBTranslatedValue >&& rows,
      const typename DatabaseTable::template DBVector< IsMissing >&  rows_have_missing_vals) {
    // check that the new rows values are compatible with the values of
    // the variables stored within the translators
    for (const auto& new_row: rows) {
      if (!_isRowCompatible_(new_row)) {
        if (new_row.size() != _translators_.size()) {
          GUM_ERROR(SizeError,
                    "The new row has " << new_row.size()
                                       << " elements whereas the database table has "
                                       << _translators_.size() << " columns")
        } else {
          GUM_ERROR(InvalidArgument, "the new row is not compatible with the current translators")
        }
      }
    }

    IDatabaseTable< DBTranslatedValue >::insertRows(std::move(rows), rows_have_missing_vals);
  }

  /// insert a set of new DBRows at the end of the database
  void DatabaseTable::insertRows(
      const typename DatabaseTable::template Matrix< DBTranslatedValue >& new_rows,
      const typename DatabaseTable::template DBVector< IsMissing >&       rows_have_missing_vals) {
    // check that the new rows values are compatible with the values of
    // the variables stored within the translators
    for (const auto& new_row: new_rows) {
      if (!_isRowCompatible_(new_row)) {
        if (new_row.size() != _translators_.size()) {
          GUM_ERROR(SizeError,
                    "The new row has " << new_row.size()
                                       << " elements whereas the database table has "
                                       << _translators_.size() << " columns")
        } else {
          GUM_ERROR(InvalidArgument, "the new row is not compatible with the current translators")
        }
      }
    }

    IDatabaseTable< DBTranslatedValue >::insertRows(new_rows, rows_have_missing_vals);
  }

  /// insert a set of new DBRows at the end of the database
  void DatabaseTable::insertRows(typename DatabaseTable::template Matrix< DBCell >&& new_rows) {
    GUM_ERROR(NotImplementedYet, "not implemented yet")
  }

  /// insert a set of new DBRows at the end of the database
  void
      DatabaseTable::insertRows(const typename DatabaseTable::template Matrix< DBCell >& new_rows) {
    GUM_ERROR(NotImplementedYet, "not implemented yet")
  }

  /// erase the content of the database, including the names of the variables
  void DatabaseTable::clear() {
    _translators_.clear();
    _ignored_cols_.clear();
    IDatabaseTable< DBTranslatedValue >::clear();
  }

  std::size_t DatabaseTable::_getKthIndex_(const std::size_t k, const bool k_is_input_col) const {
    if (k_is_input_col) {
      const std::size_t nb_trans = _translators_.size();
      for (std::size_t i = std::size_t(0); i < nb_trans; ++i) {
        if (_translators_.inputColumn(i) == k) { return i; }
      }
      return nb_trans + 1;
    } else {
      return k;
    }
  }

  void DatabaseTable::insertRow(typename DatabaseTable::template Row< DBTranslatedValue >&& new_row,
                                const typename DatabaseTable::IsMissing contains_missing_data) {
    // check that the new rows values are compatible with the values of
    // the variables stored within the translators
    if (!_isRowCompatible_(new_row)) {
      if (new_row.size() != _translators_.size()) {
        GUM_ERROR(SizeError,
                  "The new row has " << new_row.size()
                                     << " elements whereas the database table has "
                                     << _translators_.size() << " columns")
      } else {
        GUM_ERROR(InvalidArgument, "the new row is not compatible with the current translators")
      }
    }

    IDatabaseTable< DBTranslatedValue >::insertRow(std::move(new_row), contains_missing_data);
  }

  void DatabaseTable::insertRow(
      const typename DatabaseTable::template Row< DBTranslatedValue >& new_row,
      const typename DatabaseTable::IsMissing                          contains_missing_data) {
    // check that the new rows values are compatible with the values of
    // the variables stored within the translators
    if (!_isRowCompatible_(new_row)) {
      if (new_row.size() != _translators_.size()) {
        GUM_ERROR(SizeError,
                  "The new row has " << new_row.size()
                                     << " elements whereas the database table has "
                                     << _translators_.size() << " columns")
      } else {
        GUM_ERROR(InvalidArgument, "the new row is not compatible with the current translators")
      }
    }

    IDatabaseTable< DBTranslatedValue >::insertRow(new_row, contains_missing_data);
  }
}   // namespace gum::learning

#endif /* DOXYGEN_SHOULD_SKIP_THIS */
