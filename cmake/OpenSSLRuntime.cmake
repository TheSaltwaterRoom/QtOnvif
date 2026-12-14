# Match the Qt MSVC kit's dynamic CRT without patching the source archive.
file(READ Makefile contents)
string(REPLACE "/MT /Zl" "${CRT}" contents "${contents}")
file(WRITE Makefile "${contents}")
