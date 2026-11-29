############################################################################
#   This file is part of the aGrUM/pyAgrum library.                        #
#                                                                          #
#   Copyright (c) 2005-2026 by                                             #
#       - Pierre-Henri WUILLEMIN(_at_LIP6)                                 #
#       - Christophe GONZALES(_at_AMU)                                     #
#                                                                          #
#   The aGrUM/pyAgrum library is free software; you can redistribute it    #
#   and/or modify it under the terms of either :                           #
#                                                                          #
#    - the GNU Lesser General Public License as published by               #
#      the Free Software Foundation, either version 3 of the License,      #
#      or (at your option) any later version,                              #
#    - the MIT license (MIT),                                              #
#    - or both in dual license, as here.                                   #
#                                                                          #
#   (see https://agrum.gitlab.io/articles/dual-licenses-lgplv3mit.html)    #
#                                                                          #
#   This aGrUM/pyAgrum library is distributed in the hope that it will be  #
#   useful, but WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED,          #
#   INCLUDING BUT NOT LIMITED TO THE WARRANTIES MERCHANTABILITY or FITNESS #
#   FOR A PARTICULAR PURPOSE  AND NONINFRINGEMENT. IN NO EVENT SHALL THE   #
#   AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER #
#   LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE,        #
#   ARISING FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR  #
#   OTHER DEALINGS IN THE SOFTWARE.                                        #
#                                                                          #
#   See LICENCES for more details.                                         #
#                                                                          #
#   SPDX-FileCopyrightText: Copyright 2005-2026                            #
#       - Pierre-Henri WUILLEMIN(_at_LIP6)                                 #
#       - Christophe GONZALES(_at_AMU)                                     #
#   SPDX-License-Identifier: LGPL-3.0-or-later OR MIT                      #
#                                                                          #
#   Contact  : info_at_agrum_dot_org                                       #
#   homepage : http://agrum.gitlab.io                                      #
#   gitlab   : https://gitlab.com/agrumery/agrum                           #
#                                                                          #
############################################################################

"""Read the Docs build (see .readthedocs.yml): instead of running sphinx, gets the HTML built by the build_doc job of
the GitLab CI for the ref being built (the tag for a release, master for latest) and puts it where Read the Docs
serves it.

The job is the latest successful build_doc job of the ref, whatever the status of its pipeline: the endpoint
jobs/artifacts/<ref>/download only looks at the latest *successful pipeline*, which is still running when the rtd_build
job of the CI triggers this build, and never comes if any other job fails or is canceled.

GITLAB_TOKEN (environment variable of the Read the Docs project, private): a GitLab token reading the pipelines, the
jobs and the job artifacts of aGrUM, needed as long as they are not public (Settings > CI/CD > General pipelines >
Public pipelines).
"""

import io
import json
import os
import shutil
import sys
import urllib.error
import urllib.parse
import urllib.request
import zipfile

API = "https://gitlab.com/api/v4/projects/agrumery%2FaGrUM"
JOB = "build_doc"
HTML = "build/pyAgrum/release/wrappers/pyagrum/docs"  # in the artifact of build_doc (sphinx RTDDIR)
PIPELINES = 20  # latest pipelines of the ref searched for a successful build_doc
TIMEOUT = 60  # seconds without answer of the server before giving up


def fail(message: str):
  print(message, file=sys.stderr)
  sys.exit(1)


def get(path: str) -> bytes:
  request = urllib.request.Request(API + path)
  token = os.environ.get("GITLAB_TOKEN")
  if token:
    request.add_unredirected_header("PRIVATE-TOKEN", token)  # not sent to the storage the artifacts redirect to
  try:
    # follows the redirect of the artifacts to their storage; the timeout bounds each network operation, not the
    # whole download
    with urllib.request.urlopen(request, timeout=TIMEOUT) as response:
      return response.read()
  except urllib.error.HTTPError as error:  # before URLError, of which it is a subclass
    if error.code in (401, 403):
      fail(f"HTTP {error.code} on {path}: access denied (GITLAB_TOKEN missing, invalid or lacking a permission).")
    fail(f"HTTP {error.code} on {path}")
  except urllib.error.URLError as error:
    fail(f"Network error on {path}: {error.reason}")
  except TimeoutError:
    fail(f"No answer within {TIMEOUT} s on {path}")


def getJSON(path: str):
  try:
    return json.loads(get(path))
  except json.JSONDecodeError as error:
    fail(f"Invalid JSON on {path}: {error}")


def latestJob(ref: str) -> dict:
  query = urllib.parse.urlencode({"ref": ref, "order_by": "id", "sort": "desc", "per_page": PIPELINES})
  for pipeline in getJSON(f"/pipelines?{query}"):
    for job in getJSON(f"/pipelines/{pipeline['id']}/jobs?scope[]=success&per_page=100"):
      if job["name"] == JOB:
        return job
  # On a new tag, Read the Docs starts before build_doc is done: the rtd_build job of the CI triggers this build again
  # once build_doc succeeded.
  fail(f"No successful {JOB} job in the latest {PIPELINES} pipelines of '{ref}' (yet).")


def main():
  ref = os.environ["READTHEDOCS_GIT_IDENTIFIER"]
  output = os.path.join(os.environ["READTHEDOCS_OUTPUT"], "html")

  job = latestJob(ref)
  print(f"Serving the HTML of {job['web_url']} (commit {job['commit']['short_id']} of '{ref}')")

  with zipfile.ZipFile(io.BytesIO(get(f"/jobs/{job['id']}/artifacts"))) as archive:
    archive.extractall("artifact")
  html = os.path.join("artifact", HTML)
  if not os.path.isfile(os.path.join(html, "index.html")):
    fail(f"No {HTML}/index.html in the artifact of {job['web_url']}")

  shutil.copytree(html, output, dirs_exist_ok=True)
  print(f"HTML copied to {output}")


if __name__ == "__main__":
  main()
