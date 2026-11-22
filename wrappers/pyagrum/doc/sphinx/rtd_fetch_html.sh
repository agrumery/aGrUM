#!/bin/bash
# Read the Docs build (see .readthedocs.yml): instead of running sphinx, gets the
# HTML built by the build_doc job of the GitLab CI for the ref being built (the
# tag for a release, master for latest) and puts it where Read the Docs serves it.
#
# GITLAB_TOKEN (environment variable of the Read the Docs project, private): a
# GitLab token with the read_api scope, needed as long as the job artifacts of
# aGrUM are not public (Settings > CI/CD > General pipelines > Public pipelines).
set -euo pipefail

ref="$READTHEDOCS_GIT_IDENTIFIER"
# the ref is a path segment of the API URL: the / of a branch name (doc/xxx) must be encoded
url="https://gitlab.com/api/v4/projects/agrumery%2FaGrUM/jobs/artifacts/${ref//\//%2F}/download?job=build_doc"
html="build/pyAgrum/release/wrappers/pyagrum/docs" # artifact of build_doc (sphinx RTDDIR)

auth=()
if [ -n "${GITLAB_TOKEN:-}" ]; then
  auth=(--header "PRIVATE-TOKEN: ${GITLAB_TOKEN}")
fi

echo "Downloading the build_doc artifact of '${ref}'"
status=$(curl --silent --show-error --location "${auth[@]}" -o doc.zip -w '%{http_code}' "$url")
case "$status" in
  200) ;;
  401 | 403)
    echo "HTTP ${status}: access to the artifacts of aGrUM denied (GITLAB_TOKEN missing or invalid)."
    exit 1
    ;;
  404)
    # On a new tag, Read the Docs starts before build_doc is done: the rtd_build
    # job of the CI triggers this build again once the artifact exists.
    echo "HTTP 404: no successful build_doc job (or expired artifact) for '${ref}' yet."
    exit 1
    ;;
  *)
    echo "HTTP ${status} while downloading ${url}"
    exit 1
    ;;
esac

python -m zipfile -e doc.zip .
test -f "$html/index.html" || { echo "No $html/index.html in the build_doc artifact"; exit 1; }

mkdir -p "$READTHEDOCS_OUTPUT/html"
cp -r "$html/." "$READTHEDOCS_OUTPUT/html/"
echo "HTML of '${ref}' copied to $READTHEDOCS_OUTPUT/html"
