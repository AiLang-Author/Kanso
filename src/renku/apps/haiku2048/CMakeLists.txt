# WindowBoard.cpp #includes NumberView.cpp. The upstream Makefile does
# not list NumberView.cpp in SRCS, so it is not a second translation unit.
renku_port_program(Haiku2048
    OUTPUT_NAME 2048
    EXCLUDE NumberView.cpp
)
