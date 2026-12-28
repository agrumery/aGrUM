#!/bin/zsh
# NB: the CI runs this script with `bash $OSX_TEST_ARM` (the shebang is then
# ignored): keep it valid for both bash and zsh.

# Tests the wheel(s) of wheels/ in a throwaway venv, private to this job.
#
# The conda env given as parameter (py311, ..., py315) is only used as the base
# interpreter: nothing is installed in it anymore. Before, the wheel was
# pip-(un)installed directly in the shared conda env, so two concurrent jobs on
# the same Python version broke each other, a cancelled job left pyAgrum
# installed, and the test dependencies were frozen at the env's creation date.
# The dependencies now come fresh from requirements.txt, as on Linux (pip's
# per-user cache makes it fast after the first job).

# Source .zshrc to set up the environment (conda)
source /Users/agrum/.zshrc

set -e -x

# Check for the required parameter
if [[ "$#" -ne 1 ]]; then
    echo "Error: Expected one parameter for the conda environment."
    exit 1
fi

CONDA_ENV=$1
echo "Using environment (base interpreter): ${CONDA_ENV}"

echo "Activating conda environment: ${CONDA_ENV}"
conda activate ${CONDA_ENV}

VENV="${TMPDIR:-/tmp}/pyagrum-test-${CI_JOB_ID}"
PY="${VENV}/bin/python"

# Same job id = a retried job: start from scratch. Removed on any exit.
rm -rf "${VENV}"
trap 'rm -rf "${VENV}"' EXIT

echo "Creating the job venv: ${VENV}"
python -m venv "${VENV}"

echo "Installing the test requirements..."
"${PY}" -m pip install --upgrade pip
# Wheels only: if PyPI fails to serve a package, pip would otherwise backtrack to an old source
# distribution and fail later, compiling it, with a misleading error.
# constraints.txt makes this failure quick, and a new try is usually enough.
REQ_DIR="${CI_PROJECT_DIR}/wrappers/pyagrum/testunits"
for attempt in 1 2 3; do
  "${PY}" -m pip install --only-binary=:all: -c "${REQ_DIR}/constraints.txt" -r "${REQ_DIR}/requirements.txt" && break
  [[ ${attempt} -lt 3 ]] || exit 1
  sleep 30
done

echo "Installing new wheels..."
"${PY}" -m pip install "${CI_PROJECT_DIR}"/wheels/*.whl

echo "Running gumTest.py to test the pyAgrum installation..."
"${PY}" "${CI_PROJECT_DIR}/wrappers/pyagrum/testunits/gumTest.py"

echo "Script execution completed successfully."
