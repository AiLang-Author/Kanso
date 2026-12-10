file(GLOB_RECURSE SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/*.cpp")
list(FILTER SOURCES EXCLUDE REGEX "/tests/")
add_library(renku_network STATIC ${SOURCES})
target_include_directories(renku_network PRIVATE
	${RENKU_SOURCE_DIR}/libs/include/flat
	${CMAKE_CURRENT_SOURCE_DIR}
	${CMAKE_CURRENT_SOURCE_DIR}/libnetapi
	${RENKU_SOURCE_DIR}/kits/support
	${RENKU_SOURCE_DIR}/kits/app
)
renku_configure_kit(renku_network)
find_package(OpenSSL 3 REQUIRED)
target_compile_definitions(renku_network PRIVATE
	OPENSSL_API_COMPAT=30000
	OPENSSL_NO_DEPRECATED=1
)
find_package(CURL REQUIRED)
target_link_libraries(renku_network PUBLIC
	renku_app
	renku_shared
	OpenSSL::SSL
	OpenSSL::Crypto
	CURL::libcurl
)
