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

"""
collection of utilities for `pyagrum.lib`
"""

from __future__ import annotations

import csv
from collections import namedtuple

import IPython.display
import matplotlib.pyplot as plt
import numpy as np
import pydot as dot
from matplotlib_inline.backend_inline import set_matplotlib_formats

import pyagrum


def setDarkTheme() -> None:
  """change the color for arcs and text in graphs to be more visible in dark theme"""
  pyagrum.config["dot", "arcColor"] = "#AAAAAA"


def setLightTheme() -> None:
  """change the color for arcs and text in graphs to be more visible in light theme"""
  pyagrum.config["dot", "arcColor"] = "#4A4A4A"


def getBlackInTheme() -> str:
  """return the color used for arc and text in graphs"""
  return pyagrum.config["dot", "arcColor"]


def showApproximationScheme(apsc: pyagrum.ApproximationScheme, scale=np.log10) -> None:
  """
  Show the state of an approximation algorithm.

  Parameters
  ----------
  apsc: pyagrum.ApproximationScheme
    the approximation algorithm
  scale: callable
    a function to apply to the history values
  """
  if apsc.verbosity():
    set_matplotlib_formats(pyagrum.config["notebook", "graphFormat"])
    if len(apsc.history()) < 10:
      plt.xlim(1, 10)
    else:
      plt.xlim(1, len(apsc.history()))
    plt.title(f"Time : {apsc.currentTime()}s | Iterations : {apsc.nbrIterations()} | Epsilon : {apsc.epsilon()}")
    plt.plot(scale(apsc.history()), "g")


def animApproximationScheme(apsc: pyagrum.ApproximationScheme, scale=np.log10) -> None:
  """
  Show an animated version of an approximation algorithm.

  In a notebook, the figure is updated at each step of the algorithm. Elsewhere, the curve is drawn in the current
  matplotlib figure, without live update.

  Parameters
  ----------
  apsc: pyagrum.ApproximationScheme
    the approximation algorithm
  scale: callable
    a function to apply to the history values
  """
  f = plt.gcf()
  # a display_id lets us update the figure in place instead of clearing and
  # redisplaying it on every progress step, which avoids a flickering effect
  # (outside an IPython kernel, there is no display handle)
  display_handle = IPython.display.display(f, display_id=True)

  def refresh():
    if display_handle is not None:
      display_handle.update(f)

  h = pyagrum.PythonApproximationListener(apsc._asIApproximationSchemeConfiguration())
  apsc.setVerbosity(True)
  apsc.listener = h

  def stopper(x):
    plt.title(f"{x} \n Time : {apsc.currentTime()}s | Iterations : {apsc.nbrIterations()} | Epsilon : {apsc.epsilon()}")
    refresh()
    if display_handle is not None:
      # the figure is already shown (and up to date) in the display: closed, it is not shown a second time at the
      # end of the cell by the inline backend of matplotlib
      plt.close(f)

  def progresser(x, y, z):
    if len(apsc.history()) < 10:
      plt.xlim(1, 10)
    else:
      plt.xlim(1, len(apsc.history()))
    plt.plot(scale(apsc.history()), "g")
    refresh()

  h.setWhenStop(stopper)
  h.setWhenProgress(progresser)


DotPoint = namedtuple("DotPoint", ["x", "y"])


def dot_layout(g: dot.Dot) -> dict[str, DotPoint]:
  """
  extract the layout from a dot graph

  Parameters
  ----------
  g : pydot.Dot
    the graph

  Returns
  -------
  dict[str,tuple[float, float]]
     the layout i.e. the position of each node, identified by their name.
  """
  return {
    l[1]: DotPoint(float(l[2]), float(l[3]))
    for l in csv.reader(g.create(format="plain").decode("utf8").split("\n"), delimiter=" ", quotechar='"')
    if len(l) > 3 and l[0] == "node"
  }


def apply_dot_layout(g: dot.Dot, layout: dict[str, DotPoint]) -> None:
  """
  apply a layout to a dot graph

  Parameters
  ----------
  g : pydot.Dot
    the graph

  layout : dict[str,tuple[float, float]]
     the layout i.e. the position of each node, identified by their name.
  """
  g.set_layout("fdp")  # force directed placement
  for n in g.get_nodes():
    name = n.get_name()
    if name in {"edge", "node", "graph"}:  # default attributes for all following nodes or edges, or for the graph
      continue
    if name[0] == '"':
      pos = layout[name[1:-1]]
    else:
      pos = layout[name]
    n.set_pos(f'"{pos.x:.2f},{pos.y:.2f}!"')


async def async_html2image(htmlcontent: str, filename: str):
  """
  convert an html content to an image. The format is determined by the extension of the filename.
  This function is asynchronous and uses playwright. To install playwright, use *pip install playwright* and then *playwright install*.

  Parameters
  ----------
  htmlcontent : str
    the html content to convert
  filename: str
    the filename of the image to create. The format is determined by the extension of the filename (at least pdf and png).
  """
  import os
  import tempfile

  from PIL import Image, ImageChops
  from playwright.async_api import async_playwright

  def _white_bbox(path: str):
    """Return the bounding box of non-white pixels in an image."""
    img = Image.open(path).convert("RGB")
    bbox = ImageChops.difference(img, Image.new("RGB", img.size, (255, 255, 255))).getbbox()
    return img, bbox or (0, 0, img.width, img.height)

  playwright = await async_playwright().start()
  browser = await playwright.chromium.launch(headless=True)
  page = await browser.new_page()
  await page.set_content(htmlcontent, wait_until="networkidle")

  if filename.endswith(".pdf"):
    with tempfile.NamedTemporaryFile(suffix=".png", delete=False) as tmp:
      tmp_path = tmp.name
    try:
      await page.screenshot(path=tmp_path, full_page=True, type="png")
      _, (x0, y0, x1, y1) = _white_bbox(tmp_path)
      w = x1 - x0 + pyagrum.config.typed["notebook", "exportPdfMarginX"]
      h = y1 - y0 + pyagrum.config.typed["notebook", "exportPdfMarginY"]
    finally:
      os.unlink(tmp_path)
    await page.add_style_tag(
      content=f"@page {{ size: {w}px {h}px; margin: 0; }} * {{ -webkit-print-color-adjust: exact; print-color-adjust: exact; }}"
    )
    await page.pdf(path=filename, scale=1, print_background=True, prefer_css_page_size=True)
  else:
    fmt = filename.split(".")[-1]
    await page.screenshot(path=filename, full_page=True, type="jpeg" if fmt in ("jpg", "jpeg") else "png")
    img, bbox = _white_bbox(filename)
    img.crop(bbox).save(filename)


# make a version of async_html2image that is not asynchronous, for backward compatibility and ease of use (but it will block the execution while the image is being created)
def html2image(htmlcontent: str, filename: str) -> None:
  """
  convert an html content to an image. The format is determined by the extension of the filename.
  This function is synchronous and uses playwright. To install playwright, use *pip install playwright* and then *playwright install*.

  Parameters
  ----------
  htmlcontent : str
    the html content to convert
  filename: str
    the filename of the image to create. The format is determined by the extension of the filename (at least pdf and png).
  """
  import asyncio
  import concurrent.futures

  import pyagrum.lib.utils as gumutils

  coro = gumutils.async_html2image(htmlcontent, filename)
  try:
    asyncio.get_running_loop()
    # Inside a running event loop (e.g. Jupyter): run in a separate thread
    with concurrent.futures.ThreadPoolExecutor() as pool:
      pool.submit(asyncio.run, coro).result()
  except RuntimeError:
    asyncio.run(coro)
