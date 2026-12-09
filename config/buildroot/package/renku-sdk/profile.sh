# Login shells. Non-interactive ssh does not read this; the make/cmake/ninja
# wrappers apply the same job cap and toolchain file.
export CMAKE_TOOLCHAIN_FILE="${CMAKE_TOOLCHAIN_FILE:-/usr/share/renku/renku-sdk.cmake}"
if [ -z "$CMAKE_BUILD_PARALLEL_LEVEL" ] && [ -x /usr/lib/renku/renku-jobs ]; then
	CMAKE_BUILD_PARALLEL_LEVEL=$(/usr/lib/renku/renku-jobs)
	export CMAKE_BUILD_PARALLEL_LEVEL
fi
