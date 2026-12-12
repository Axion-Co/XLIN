self.description = "Query info on a package"

p = pmpkg("foobar")
p.files = ["bin/foobar"]
p.desc = "test description"
p.groups = ["foo"]
p.url = "https://example.org/"
p.license = "GPL2"
p.arch = "i686"
p.packager = "Xlin"

self.addpkg2db("local", p)

self.args = "-Qi %s" % p.name

self.addrule("XPM_RETCODE=0")
self.addrule("XPM_OUTPUT=^Name.*%s" % p.name)
self.addrule("XPM_OUTPUT=^Description.*%s" % p.desc)
