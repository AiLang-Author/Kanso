# AOS Init fork. The host AILang compiler emits a static ELF (no libc).
# Import.* is resolved from the process cwd, so every compile runs in
# this directory. The buildroot hook in package/renku/renku.mk does the
# same and installs the binaries as /sbin/init and /usr/sbin/renku-svc.

set(AILANG_COMPILER "/home/bob/Ailang-Self-Hosting-/ailang.x"
    CACHE FILEPATH "AILang compiler used to build Renku PID 1")

if(EXISTS "${AILANG_COMPILER}")
    set(RENKU_INIT_DIR "${CMAKE_CURRENT_SOURCE_DIR}")
    set(RENKU_INIT_BIN "${CMAKE_CURRENT_BINARY_DIR}/renku-init")
    set(RENKU_SVC_BIN "${CMAKE_CURRENT_BINARY_DIR}/renku-svc")
    set(RENKU_STUB_BIN "${CMAKE_CURRENT_BINARY_DIR}/renku-svc-stub")

    add_custom_command(
        OUTPUT "${RENKU_STUB_BIN}"
        COMMAND "${RENKU_INIT_DIR}/ailangc.sh" "${AILANG_COMPILER}" tests/stub_service.ailang -o "${RENKU_STUB_BIN}"
        WORKING_DIRECTORY "${RENKU_INIT_DIR}"
        DEPENDS
            tests/stub_service.ailang
            Control.ailang
            Util.ailang
            Syscalls.ailang
        VERBATIM
    )
    add_custom_command(
        OUTPUT "${RENKU_SVC_BIN}"
        COMMAND "${RENKU_INIT_DIR}/ailangc.sh" "${AILANG_COMPILER}" ServiceDaemonMain.ailang -o "${RENKU_SVC_BIN}"
        WORKING_DIRECTORY "${RENKU_INIT_DIR}"
        DEPENDS
            "${RENKU_STUB_BIN}"
            ServiceDaemonMain.ailang
            ServiceDaemon.ailang
            Control.ailang
            Util.ailang
            Syscalls.ailang
        VERBATIM
    )
    add_custom_command(
        OUTPUT "${RENKU_INIT_BIN}"
        COMMAND "${RENKU_INIT_DIR}/ailangc.sh" "${AILANG_COMPILER}" Init.ailang -o "${RENKU_INIT_BIN}"
        WORKING_DIRECTORY "${RENKU_INIT_DIR}"
        DEPENDS
            "${RENKU_SVC_BIN}"
            Init.ailang
            Schema.ailang
            Control.ailang
            Util.ailang
            Syscalls.ailang
        VERBATIM
    )
    add_custom_target(renku_init_bins ALL DEPENDS
        "${RENKU_INIT_BIN}" "${RENKU_SVC_BIN}" "${RENKU_STUB_BIN}")

    if(RENKU_BUILD_TESTS)
        add_test(
            NAME init_syscalls
            COMMAND "${CMAKE_SOURCE_DIR}/scripts/check_init_syscalls.sh")
        add_test(
            NAME init_lane
            COMMAND "${RENKU_INIT_DIR}/tests/run_init_tests.sh"
                    "${RENKU_INIT_BIN}" "${RENKU_SVC_BIN}" "${RENKU_STUB_BIN}")
        set_tests_properties(init_lane PROPERTIES
            TIMEOUT 180
            REQUIRED_FILES "${RENKU_INIT_BIN};${RENKU_SVC_BIN};${RENKU_STUB_BIN}")
    endif()
else()
    message(STATUS "ailang.x not found at ${AILANG_COMPILER}; skipping Renku init")
endif()
