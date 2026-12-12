self.description = "Get info on package from a sync db"

sp = pmpkg("dummy")
sp.files = ["bin/dummy",
            "usr/man/man1/dummy.1"]
sp.desc = "test description"
sp.groups = ["foo"]
sp.url = "https://example.org/"
sp.license = "GPL2"
sp.arch = "i686"
sp.packager = "Xlin"
sp.md5sum = "00000000000000000000000000000000"

self.addpkg2db("sync", sp)

self.args = "-Si %s" % sp.name

self.addrule("XPM_RETCODE=0")
self.addrule("XPM_OUTPUT=^Name.*%s" % sp.name)
self.addrule("XPM_OUTPUT=^Description.*%s" % sp.desc)
