/*
 * Inserts the shared navigation tree (window.PYAGRUM_NAV, see _static/nav.js) in the left margin.
 *
 * The tree is rendered for the root document: relative links are prefixed by the path from the
 * current page to the root, then the current page and its ancestors get the "current" class,
 * as sphinx_rtd_theme does when it embeds the tree in each page.
 */
// a directory url (".../dir/") and the link to its index (".../dir/index.html") are the same page
function pyagrumNormPath(path) {
  return path.replace(/\/index\.html$/, "/");
}

function pyagrumInsertNav(container, root) {
  if (typeof window.PYAGRUM_NAV !== "string") {
    return;
  }
  container.insertAdjacentHTML("beforeend", window.PYAGRUM_NAV);

  var here = pyagrumNormPath(window.location.pathname);
  var current = null;
  var links = container.querySelectorAll("a[href]");
  for (var i = 0; i < links.length; i++) {
    var a = links[i];
    var href = a.getAttribute("href");
    if (!/^([a-z][a-z0-9+.-]*:|#|\/)/i.test(href)) {
      href = root + href;
      a.setAttribute("href", href);
    }
    // the entry of the page itself (its sections are the entries with an anchor)
    if (current === null && pyagrumNormPath(a.pathname) === here && href.indexOf("#") < 0) {
      current = a;
    }
  }

  if (current !== null) {
    current.classList.add("current");
    for (var node = current.parentNode; node !== container; node = node.parentNode) {
      if (node.tagName === "LI" || node.tagName === "UL") {
        node.classList.add("current");
      }
    }
  }
}
