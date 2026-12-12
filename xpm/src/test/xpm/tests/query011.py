self.description = "Query info on a package (optdep install status [installed])"

optstr = "dep: for foobar"

pkg = pmpkg("dummy", "1.0-2")
pkg.optdepends = [optstr]
self.addpkg2db("local", pkg)

dep = pmpkg("dep")
self.addpkg2db("local", dep)

self.args = "-Qi %s" % pkg.name

self.addrule("XPM_RETCODE=0")
self.addrule("XPM_OUTPUT=^Optional Deps.*%s \[installed\]$" % optstr)
