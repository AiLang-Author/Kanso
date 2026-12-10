file(GLOB_RECURSE SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/*.cpp")
list(FILTER SOURCES EXCLUDE REGEX "/tests/")
add_library(kanso_network STATIC ${SOURCES})
target_include_directories(kanso_network PRIVATE
	${KANSO_SOURCE_DIR}/libs/include/flat
	${CMAKE_CURRENT_SOURCE_DIR}
	${CMAKE_CURRENT_SOURCE_DIR}/libnetapi
	${KANSO_SOURCE_DIR}/kits/support
	${KANSO_SOURCE_DIR}/kits/app
)
kanso_configure_kit(kanso_network)
find_package(OpenSSL 3 REQUIRED)
target_compile_definitions(kanso_network PRIVATE
	OPENSSL_API_COMPAT=30000
	OPENSSL_NO_DEPRECATED=1
)
find_package(CURL REQUIRED)
target_link_libraries(kanso_network PUBLIC
	kanso_app
	kanso_shared
	OpenSSL::SSL
	OpenSSL::Crypto
	CURL::libcurl
)
