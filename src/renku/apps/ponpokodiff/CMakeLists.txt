# DirectoryData.cpp is not in the upstream Makefile. It does not
# compile, and nothing else includes it.
renku_port_program(PonpokoDiff
    EXCLUDE DirectoryData.cpp
)
