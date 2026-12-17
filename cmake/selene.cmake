# Selene — identity of the Switch 1 build.
#
# Selene is a fork of Moonlight-Switch by XITRIX (GPLv3). This file keeps the
# fork's own name, version and author apart from the upstream VERSION_* values
# so merges from upstream stay simple.

set(SELENE_NAME "Selene")
set(SELENE_AUTHOR "Ezerkk")

set(SELENE_VERSION_MAJOR 0)
set(SELENE_VERSION_MINOR 1)
set(SELENE_VERSION_PATCH 0)
set(SELENE_VERSION "${SELENE_VERSION_MAJOR}.${SELENE_VERSION_MINOR}.${SELENE_VERSION_PATCH}")

# Upstream code this fork is based on. Update by hand after every merge from
# XITRIX/Moonlight-Switch (upstream/master). The upstream CMakeLists says 1.6.0,
# but the latest published upstream release is v1.5.0, hence "-dev".
set(SELENE_UPSTREAM_BASE "1.6.0-dev (5a53717)")

set(SELENE_ICON ${CMAKE_CURRENT_SOURCE_DIR}/resources/img/selene_icon.jpg)

# Applies the Selene compile definitions to the app target (Switch 1 only).
function(selene_apply_definitions target)
    if (PLATFORM_SWITCH AND NOT PLATFORM_SWITCH2)
        target_compile_definitions(${target} PRIVATE
            SELENE_BUILD=1
            SELENE_VERSION="${SELENE_VERSION}"
            SELENE_UPSTREAM_BASE="${SELENE_UPSTREAM_BASE}")
    endif ()
endfunction()
