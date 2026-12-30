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








// the public toFast (with a filename) is defined below in %pythoncode
%rename(_toFast) gum::BayesNet::toFast;
// BNMutilation is used by pyagrum.mutilateBN only
%rename(_BNMutilation) gum::BNMutilation<double>;

// macro from graphs.i
// an %ignore with a signature matches only the parameter types as written in the header (no gum:: qualification)

%ignore gum::BayesNet<double>::add(const DiscreteVariable&, MultiDimImplementation<double>*);
%ignore gum::BayesNet<double>::add(const DiscreteVariable&, MultiDimImplementation<double>*, NodeId);

%ignore *::beginNodes;
%ignore *::endNodes;
%ignore *::beginNodesSafe;
%ignore *::endNodesSafe;
%ignore *::beginArcs;
%ignore *::endArcs;
%ignore *::beginEdges;
%ignore *::endEdges;
%ignore *::variables;

%include "extensions/BNGenerator.h"
%{
#include "extensions/BNGenerator.h"
%}

%define IMPROVE_BAYESNET_API(classname)
IMPROVE_DIRECTED_GRAPHICAL_MODEL_API(classname);
%enddef

IMPROVE_BAYESNET_API(gum::IBayesNet);
IMPROVE_BAYESNET_API(gum::BayesNet);
IMPROVE_BAYESNET_API(gum::BayesNetFragment);

// a fragment only references its Bayesian network: the Python fragment keeps it alive
%pythonappend gum::BayesNetFragment<double>::BayesNetFragment %{
  self._model=bn
%}

// an EssentialGraph is a CPDAG: its read access is the one of CPDAG
%ignore gum::MarkovBlanket::nodes const;
%{
#include <agrum/BN/algorithms/essentialGraph.h>
%}
ADD_GUM_IO_TO_GRAPH(gum::EssentialGraph)
ADD_GUM_GRAPH_READERS(gum::EssentialGraph, EssentialGraph)


%define IMPROVE_CONCRETEBAYESNET_API(classname)
%extend classname {
%pythoncode {
def addVariables(self,listFastVariables,default_nbr_mod=2):
   """
   Add a list of variable in the form of 'fast' syntax.

   Parameters
   ----------
   listFastVariables: list[str]
     the list of variables in 'fast' syntax.
   default_nbr_mod: int
     the number of modalities for the variable if not specified following :ref:`fast syntax<Quick specification of (randomly parameterized) graphical models>`. Note that default_nbr_mod=1 is
     mandatory to create variables with only one modality (for utility for instance).

   Returns
   -------
   list[int]
     the list of created ids.
   """
   return [self.add(descr,default_nbr_mod) for descr in listFastVariables]

def addArcs(self,listArcs):
  """
  add a list of arcs in te model.

  Parameters
  ----------
  listArcs : list[tuple[int | str, int | str]]
    the list of arcs
  """
  self.beginTopologyTransformation()
  for arc in listArcs:
    self.addArc(*arc)
  self.endTopologyTransformation()
}
}
%enddef
IMPROVE_CONCRETEBAYESNET_API(gum::BayesNet);

// the structure listeners need only the DAG and the variables: a BayesNetFragment has them too
%define ADD_BN_STRUCTURE_LISTENER(classname)
%extend classname {
%pythoncode {
def addStructureListener(self,whenNodeAdded=None,whenNodeDeleted=None,whenArcAdded=None,whenArcDeleted=None):
    """
    Add the listeners in parameters to the list of existing ones.

    Parameters
    ----------
    whenNodeAdded : lambda expression
      a function for when a node is added
    whenNodeDeleted : lambda expression
      a function for when a node is removed
    whenArcAdded : lambda expression
      a function for when an arc is added
    whenArcDeleted : lambda expression
      a function for when an arc is removed

    Returns
    -------
    pyagrum.PythonBNListener | None
      the new listener (kept alive by the model), on which other functions can be set; None if no function is given
    """
    if [whenNodeAdded,whenNodeDeleted,whenArcAdded,whenArcDeleted]==[None,None,None,None]:
      return None

    if not hasattr(self,"_listeners"):
      self._listeners=[]

    nl = PythonBNListener(self, self._variableNodeMap())
    if whenNodeAdded is not None:
      nl.setWhenNodeAdded(whenNodeAdded)
    if whenNodeDeleted is not None:
      nl.setWhenNodeDeleted(whenNodeDeleted)
    if whenArcAdded is not None:
      nl.setWhenArcAdded(whenArcAdded)
    if whenArcDeleted is not None:
      nl.setWhenArcDeleted(whenArcDeleted)

    self._listeners.append(nl)
    return nl
}
}
%enddef
ADD_BN_STRUCTURE_LISTENER(gum::BayesNet);
ADD_BN_STRUCTURE_LISTENER(gum::BayesNetFragment);

// Renamed so the public saveGUM/saveGUMstring (added below in %pythoncode) can keep named arguments
// and default indent to None: the library then uses pyagrum.config["core","jgumIndent"]
// (see gum::defaultJgumIndent()), while an explicit indent is always used as is.
%rename(_saveGUM) gum::BayesNet::saveGUM;
// the public contextualize (deprecated, with named arguments) is defined in %pythoncode; the deprecated C++
// method is called by pyagrumBNContextualize only (without the deprecation warning of the compiler)
%ignore gum::BayesNet::contextualize;
%{
#include <agrum/BN/BayesNet.h>
#if defined(__GNUC__) || defined(__clang__)
#  pragma GCC diagnostic push
#  pragma GCC diagnostic ignored "-Wdeprecated-declarations"
#elif defined(_MSC_VER)
#  pragma warning(push)
#  pragma warning(disable : 4996)
#endif
static gum::BayesNet< double > pyagrumBNContextualize(const gum::BayesNet< double >& bn,
                                                      const gum::Instantiation&     observations,
                                                      const gum::Instantiation&     interventions) {
  return bn.contextualize(observations, interventions);
}
#if defined(__GNUC__) || defined(__clang__)
#  pragma GCC diagnostic pop
#elif defined(_MSC_VER)
#  pragma warning(pop)
#endif
%}
%rename(_saveGUMstring) gum::BayesNet::saveGUMstring;

%extend gum::BayesNet {
  void loadGUM(std::string name, PyObject *l=nullptr,PyObject* binary=nullptr) {
      std::stringstream stream;
      try {
          gum::GumBNReader<GUM_SCALAR> reader(self,name,PyAgrumHelper::isBinaryGUMFile(name,binary));

          auto nbErr=reader.proceed();
          reader.showElegantErrorsAndWarnings(stream);
          if (nbErr>0) {
              reader.showErrorCounts(stream);
              GUM_ERROR(gum::FatalError,stream.str())
          }
      } catch (gum::IOError& e) {
        throw(e);
      }
  }

  void saveGUM(std::string name, PyObject* binary=nullptr, int indent=gum::defaultJgumIndent()) {
    gum::GumBNWriter<GUM_SCALAR> writer(PyAgrumHelper::isBinaryGUMFile(name,binary),indent);
    writer.write( name, *self );
  }

  std::string saveGUMstring(int indent=gum::defaultJgumIndent()) {
    gum::GumBNWriter<GUM_SCALAR> writer(false,indent);
    self->updateMetaData();
    return writer.toString(*self);
  }

  void loadGUMstring(const std::string& content) {
    std::stringstream stream;
    try {
      gum::GumBNReader<GUM_SCALAR> reader(self);
      auto nbErr=reader.proceedFromString(content);
      reader.showElegantErrorsAndWarnings(stream);
      if (nbErr>0) {
        reader.showErrorCounts(stream);
        GUM_ERROR(gum::FatalError,stream.str())
      }
    } catch (gum::IOError& e) { throw(e); }
  }

  std::string loadBIF(std::string name, PyObject *l=nullptr)
  {
      std::stringstream stream;
      std::vector<PythonLoadListener> py_listener;

      try {
          gum::BIFReader<GUM_SCALAR> reader(self,name);
          int l_size=_fillLoadListeners_(py_listener,l);
          for(int i=0 ; i<l_size ; i++) {
              GUM_CONNECT(reader.scanner(), onLoad, py_listener[i], PythonLoadListener::whenLoading);
          }

          auto nbErr=reader.proceed();
          reader.showElegantErrorsAndWarnings(stream);
          if (nbErr>0) {
              reader.showErrorCounts(stream);
              GUM_ERROR(gum::FatalError,stream.str())
          } else {
              return stream.str();
          }
      } catch (gum::IOError& e) {
        throw(e);
      }
      return "";
  };

  void saveBIF(std::string name,bool allowModificationWhenSaving=gumConfigAllowModificationWhenSaving()) {
      gum::BIFWriter<GUM_SCALAR> writer;
      writer.setAllowModification(allowModificationWhenSaving);
      writer.write( name, *self );
  };

  std::string loadDSL(std::string name, PyObject *l=nullptr)
  {
      std::stringstream stream;
      std::vector<PythonLoadListener> py_listener;

      try {
          gum::DSLReader<GUM_SCALAR> reader(self,name);
          int l_size=_fillLoadListeners_(py_listener,l);
          for(int i=0 ; i<l_size ; i++) {
              GUM_CONNECT(reader.scanner(), onLoad, py_listener[i], PythonLoadListener::whenLoading);
          }

          auto nbErr=reader.proceed();
          reader.showElegantErrorsAndWarnings(stream);
          if (nbErr>0) {
              reader.showErrorCounts(stream);
              GUM_ERROR(gum::FatalError,stream.str())
          } else {
              return stream.str();
          }
      } catch (gum::IOError& e) {
        throw(e);
      }
      return "plop";
  };

  std::string loadXDSL(std::string name, PyObject *l=nullptr)
  {
      try {
          gum::XDSLBNReader<GUM_SCALAR> reader(self,name);

          int isOK=reader.proceed();// for BIFXML, proceed() returns 0 or 1
          if (isOK==1) {
              GUM_ERROR(gum::FatalError,"Errors found in XML file")
          } else {
              return "";
          }
      } catch (gum::IOError& e) {
        throw(e);
      }
      return "";
  };

  void saveDSL(std::string name,bool allowModificationWhenSaving=gumConfigAllowModificationWhenSaving()) {
    gum::DSLWriter<GUM_SCALAR> writer;
    writer.setAllowModification(allowModificationWhenSaving);
    writer.write( name, *self );
  };

  void saveXDSL(std::string name,bool allowModificationWhenSaving=gumConfigAllowModificationWhenSaving()) {
    gum::XDSLBNWriter<GUM_SCALAR> writer;
    writer.setAllowModification(allowModificationWhenSaving);
    writer.write( name, *self );
  };

  std::string loadNET(std::string name, PyObject *l=nullptr)
  {
      std::stringstream stream;
      std::vector<PythonLoadListener> py_listener;

      try {
          gum::NetReader<GUM_SCALAR> reader(self,name);
          int l_size=_fillLoadListeners_(py_listener,l);
          for(int i=0 ; i<l_size ; i++) {
              GUM_CONNECT(reader.scanner(), onLoad, py_listener[i], PythonLoadListener::whenLoading);
          }

          auto nbErr=reader.proceed();
          reader.showElegantErrorsAndWarnings(stream);
          if (nbErr>0) {
              reader.showErrorCounts(stream);
              GUM_ERROR(gum::FatalError,stream.str())
          } else {
              return stream.str();
          }
      } catch (gum::IOError& e) {
        throw(e);
      }
      return "";
  };

  void saveNET(std::string name,bool allowModificationWhenSaving=gumConfigAllowModificationWhenSaving()) {
    gum::NetWriter<GUM_SCALAR> writer;
    writer.setAllowModification(allowModificationWhenSaving);
    writer.write( name, *self );
  };

  std::string loadBIFXML(std::string name, PyObject *l=nullptr)
  {
      std::stringstream stream;
      std::vector<PythonLoadListener> py_listener;

      try {
          gum::BIFXMLBNReader<GUM_SCALAR> reader(self,name);

          int isOK=reader.proceed();// for BIFXML, proceed() returns 0 or 1
          if (isOK==1) {
              GUM_ERROR(gum::FatalError,"Errors found in XML file")
          } else {
              return "";
          }
      } catch (gum::IOError& e) {
        throw(e);
      }
      return "";
  };

  void saveBIFXML(std::string name,bool allowModificationWhenSaving=gumConfigAllowModificationWhenSaving()) {
    gum::BIFXMLBNWriter<GUM_SCALAR> writer;
    writer.setAllowModification(allowModificationWhenSaving);
    writer.write( name, *self );
  };

  std::string loadUAI(std::string name, PyObject *l=nullptr)
  {
      std::stringstream stream;
      std::vector<PythonLoadListener> py_listener;

      try {
          gum::UAIBNReader<GUM_SCALAR> reader(self,name);
          int l_size=_fillLoadListeners_(py_listener,l);
          for(int i=0 ; i<l_size ; i++) {
              GUM_CONNECT(reader.scanner(), onLoad, py_listener[i], PythonLoadListener::whenLoading);
          }

          auto nbErr=reader.proceed();
          reader.showElegantErrorsAndWarnings(stream);
          if (nbErr>0) {
              reader.showErrorCounts(stream);
              GUM_ERROR(gum::FatalError,stream.str())
          } else {
              return stream.str();
          }
      } catch (gum::IOError& e) {
        throw(e);
      }
      return "";
  };

  void saveUAI(std::string name,bool allowModificationWhenSaving=gumConfigAllowModificationWhenSaving()) {
    gum::UAIBNWriter<GUM_SCALAR> writer;
    writer.setAllowModification(allowModificationWhenSaving);
    writer.write( name, *self );
  };

  gum::BayesNet _contextualize(PyObject* observations,PyObject* interventions) {
    gum::Instantiation instObservations;
    gum::Instantiation instInterventions;
    PyAgrumHelper::fillInstantiationFromPyObjectAndBN(self, instObservations, observations);
    PyAgrumHelper::fillInstantiationFromPyObjectAndBN(self, instInterventions, interventions);
    return pyagrumBNContextualize(*self, instObservations, instInterventions);
  };

  gum::BayesNet _contextualize(const gum::Instantiation& observations,
                               const gum::Instantiation& interventions) {
    return pyagrumBNContextualize(*self, observations, interventions);
  };

  // contextualize: both arguments may also be Instantiations, the missing one is of the same type
  %pythoncode {
def contextualize(self, observations: dict | None = None, interventions: dict | None = None) -> pyagrum.BayesNet:
  """
  Return a new Bayesian network conditioned on observations and interventions.

  Parameters
  ----------
  observations : dict, optional
    a dict mapping variable names (str) or ids (int) to observed values (str or int)
  interventions : dict, optional
    a dict mapping variable names (str) or ids (int) to intervened values (str or int)

  Returns
  -------
  pyagrum.BayesNet
    a new BayesNet representing the interventional/observational distribution

  Raises
  ------
  pyagrum.InvalidArgument
    if arguments are not dicts

  Warnings
  --------
  contextualize is deprecated after 3.4.0, use `pyagrum.mutilateBN` instead (a hard intervention removes the
  variable instead of keeping it with a deterministic CPT).
  """
  import warnings

  warnings.warn(
    "contextualize is deprecated after 3.4.0, use pyagrum.mutilateBN instead (a hard intervention removes the "
    "variable instead of keeping it with a deterministic CPT)",
    DeprecationWarning,
    stacklevel=2,
  )
  if observations is None:
    observations = Instantiation() if isinstance(interventions, Instantiation) else {}
  if interventions is None:
    interventions = Instantiation() if isinstance(observations, Instantiation) else {}
  return self._contextualize(observations, interventions)

def __getstate__(self):
    return self.saveGUMstring()

def __setstate__(self,state):
    self.__init__()
    self.loadGUMstring(state)
    return self

def saveGUM(self, name: str, binary: bool | None = None, indent: int | None = None) -> None:
  """
  Save the Bayesian network as a .jgum (text) or .bgum (binary) file.

  Parameters
  ----------
  name : str
    the name of the file
  binary : bool, optional
    True for the msgpack-based .bgum binary format, False for the JSON-based .jgum text format. By
    default, the format is given by the extension of name (binary for an unknown extension).
  indent : int, optional
    JSON indentation for the .jgum text format (ignored for the binary format): -1 for the most
    compact output, N>=0 to pretty-print with N spaces. Defaults to
    ``pyagrum.config["core","jgumIndent"]``.

  Raises
  ------
  pyagrum.InvalidArgument
    if binary contradicts the extension (``.jgum`` or ``.bgum``) of name
  """
  if indent is None:
    self._saveGUM(name, binary)
  else:
    self._saveGUM(name, binary, indent)

def saveGUMstring(self, indent: int = None) -> str:
  """
  Save the Bayesian network as a jgum string.

  Parameters
  ----------
  indent : int, optional
    JSON indentation: -1 for the most compact output, N>=0 to pretty-print with N spaces.
    Defaults to ``pyagrum.config["core","jgumIndent"]``.

  Returns
  -------
  str
    the jgum string
  """
  if indent is None:
    return self._saveGUMstring()
  return self._saveGUMstring(indent)

def toFast(self, filename: str = None) -> str:
  """
  Export the Bayesian network in *fast* syntax (the structure and the variables, not the parameters), read back by
  `pyagrum.fastBN`. A name is quoted if it would not be read back as is otherwise (see `pyagrum.quoteFastName`).

  Parameters
  ----------
  filename : str, optional
    if given, a Python file which builds the model with `pyagrum.fastBN` is written

  Returns
  -------
  str
    the fast description of the model (if filename is None)
  """
  if filename is None:
    return self._toFast()
  with open(filename, "w") as pyfile:
    print(f"import pyagrum\n\nmodel = pyagrum.fastBN({self._toFast()!r})", file=pyfile)
  }
}
