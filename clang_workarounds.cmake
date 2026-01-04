# Workarounds for ESP-IDF clang compilation issues
# These flags suppress warnings-as-errors for known ESP-IDF component issues

# After components are processed, add warning suppressions for components
# This addresses ESP-IDF issues with clang compiler

function(apply_clang_workarounds)
    if(IDF_TOOLCHAIN STREQUAL "clang")
        # Suppress parentheses-equality warning in NimBLE (bt component)
        idf_component_get_property(bt_lib bt COMPONENT_LIB)
        if(bt_lib)
            target_compile_options(${bt_lib} PRIVATE -Wno-error=parentheses-equality)
        endif()

        # Suppress warnings in wifi_provisioning (has GCC extensions incompatible with clang)
        idf_component_get_property(wifi_prov_lib wifi_provisioning COMPONENT_LIB)
        if(wifi_prov_lib)
            # Use GNU extensions mode and suppress the related warnings
            target_compile_options(${wifi_prov_lib} PRIVATE
                -Wno-error
                -Wno-error=declaration-after-statement
            )
        endif()

        # Apply aggressive size optimization for clang if CLANG_OZ is set
        # -Oz at end of flags overrides -Os
        if(DEFINED ENV{CLANG_OZ})
            message(STATUS "Applying clang -Oz optimization (overrides -Os)")
            add_compile_options(-Oz)
        endif()
    endif()
endfunction()
