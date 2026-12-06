# Shared compile settings for the kit static libraries.
# No -w: warnings are signal. RT-013 hid behind a blanket suppression.
function(renku_configure_kit target)
	set_target_properties(${target} PROPERTIES
		CXX_STANDARD 17
		CXX_STANDARD_REQUIRED ON
		CXX_EXTENSIONS OFF
		POSITION_INDEPENDENT_CODE ON
	)
	target_compile_options(${target} PRIVATE
		-std=c++17
		-Wno-multichar
		-fPIC
	)
endfunction()
