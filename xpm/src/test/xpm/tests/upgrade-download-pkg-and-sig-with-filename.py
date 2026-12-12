self.description = 'download remote packages with -U with a URL filename'
self.require_capability("gpg")
self.require_capability("curl")
self.option['SigLevel'] = ['Required']

url = self.add_simple_http_server({
    # simple
    '/simple.xpkg': 'simple',
    '/simple.xpkg.sig': {
        'headers': { 'Content-Disposition': 'attachment; filename="simple.sig-alt' },
        'body': 'simple.sig',
    },

    # content-disposition filename is now ignored
    '/cd.xpkg': {
        'headers': { 'Content-Disposition': 'attachment; filename="cd-alt.xpkg"' },
        'body': 'cd'
    },
    '/cd.xpkg.sig': 'cd.sig',

    # redirect
    '/redir.xpkg': { 'code': 303, 'headers': { 'Location': '/redir-dest.xpkg' } },
    '/redir-dest.xpkg': 'redir-dest',
    '/redir-dest.xpkg.sig': 'redir-dest.sig',

    # redirect cdn
    '/redir-cdn.xpkg': { 'code': 303, 'headers': { 'Location': '/cdn-1' } },
    '/redir-cdn.xpkg.sig': { 'code': 303, 'headers': { 'Location': '/cdn-2' } },
    '/cdn-1': 'redir-dest',
    '/cdn-2': 'redir-dest.sig',

    # content-disposition and redirect
    '/cd-redir.xpkg': { 'code': 303, 'headers': { 'Location': '/cd-redir-dest.xpkg' } },
    '/cd-redir-dest.xpkg': {
        'headers': { 'Content-Disposition': 'attachment; filename="cd-redir-dest-alt.xpkg"' },
        'body': 'cd-redir-dest'
    },
    '/cd-redir-dest.xpkg.sig': 'cd-redir-dest.sig',

    # content-disposition and redirect to cdn
    '/cd-redir-cdn.xpkg': { 'code': 303, 'headers': { 'Location': '/cdn-3' } },
    '/cd-redir-cdn.xpkg.sig': { 'code': 303, 'headers': { 'Location': '/cdn-4' } },
    '/cdn-3': {
        'headers': { 'Content-Disposition': 'attachment; filename="cdn-alt.xpkg"' },
        'body': 'cdn-alt'
    },
    '/cdn-4': {
        'headers': { 'Content-Disposition': 'attachment; filename="cdn-alt.xpkg.sig"' },
        'body': 'cdn-alt.sig'
    },

    # TODO: absolutely terrible hack to prevent xpm from attempting to
    # validate packages, which causes failure under --valgrind thanks to
    # a memory leak in gpgme that is too general for inclusion in valgrind.supp
    '/404': { 'code': 404 },

    '': 'fallback',
})

self.args = '-Uw {url}/simple.xpkg {url}/cd.xpkg {url}/redir.xpkg {url}/redir-cdn.xpkg {url}/cd-redir.xpkg {url}/cd-redir-cdn.xpkg {url}/404'.format(url=url)

# packages/sigs are not valid, error is expected
self.addrule('!XPM_RETCODE=0')

self.addrule('CACHE_FCONTENTS=simple.xpkg|simple')
self.addrule('CACHE_FCONTENTS=simple.xpkg.sig|simple.sig')

self.addrule('!CACHE_FEXISTS=cd-alt.xpkg')
self.addrule('!CACHE_FEXISTS=cd-alt.xpkg.sig')
self.addrule('CACHE_FCONTENTS=cd.xpkg|cd')
self.addrule('CACHE_FCONTENTS=cd.xpkg.sig|cd.sig')

self.addrule('!CACHE_FEXISTS=redir-dest.xpkg')
self.addrule('CACHE_FCONTENTS=redir.xpkg|redir-dest')
self.addrule('CACHE_FCONTENTS=redir.xpkg.sig|redir-dest.sig')

self.addrule('CACHE_FCONTENTS=redir-cdn.xpkg|redir-dest')
self.addrule('CACHE_FCONTENTS=redir-cdn.xpkg.sig|redir-dest.sig')

self.addrule('!CACHE_FEXISTS=cd-redir-dest-alt.xpkg')
self.addrule('!CACHE_FEXISTS=cd-redir-dest-alt.xpkg')
self.addrule('CACHE_FCONTENTS=cd-redir.xpkg|cd-redir-dest')
self.addrule('CACHE_FCONTENTS=cd-redir.xpkg.sig|cd-redir-dest.sig')

self.addrule('!CACHE_FEXISTS=cdn-3')
self.addrule('!CACHE_FEXISTS=cdn-4')
self.addrule('!CACHE_FEXISTS=cdn-alt.xpkg')
self.addrule('!CACHE_FEXISTS=cdn-alt.xpkg.sig')
self.addrule('CACHE_FCONTENTS=cd-redir-cdn.xpkg|cdn-alt')
self.addrule('CACHE_FCONTENTS=cd-redir-cdn.xpkg.sig|cdn-alt.sig')
