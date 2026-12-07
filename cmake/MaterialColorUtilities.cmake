# Material Color Utilities (upstream Google C++ HCT / Material You library)
#
# Supports offline builds by passing:
#   -DFETCHCONTENT_SOURCE_DIR_MATERIAL_COLOR_UTILITIES=/path/to/material-color-utilities

if(TARGET material_color_utilities)
    return()
endif()

include(FetchContent)

FetchContent_Declare(
    material_color_utilities
    GIT_REPOSITORY https://github.com/material-foundation/material-color-utilities.git
    GIT_TAG fac5217ed82f8e9674d4b23e590afd33862fcd2b
)

FetchContent_MakeAvailable(material_color_utilities)

# Upstream cpp/utils/utils.cc, cpp/quantize/celebi.cc, and cpp/quantize/wsmeans.cc
# use three tiny Abseil primitives (flat_hash_map, flat_hash_set, StrCat(Hex)).
# Provide a minimal, private STL compatibility shim so material_color_utilities
# builds with zero external Abseil dependency and never leaks into consumers.
set(_MCU_ABSL_SHIM_DIR "${CMAKE_BINARY_DIR}/_mcu_absl_shim")

if(NOT EXISTS "${_MCU_ABSL_SHIM_DIR}/absl/container/flat_hash_map.h")
    file(WRITE "${_MCU_ABSL_SHIM_DIR}/absl/container/flat_hash_map.h"
"#pragma once
#include <unordered_map>

namespace absl {
template <typename K, typename V, typename... Args>
using flat_hash_map = std::unordered_map<K, V, Args...>;
}  // namespace absl
"
    )
endif()

if(NOT EXISTS "${_MCU_ABSL_SHIM_DIR}/absl/container/flat_hash_set.h")
    file(WRITE "${_MCU_ABSL_SHIM_DIR}/absl/container/flat_hash_set.h"
"#pragma once
#include <unordered_set>

namespace absl {
template <typename T, typename... Args>
using flat_hash_set = std::unordered_set<T, Args...>;
}  // namespace absl
"
    )
endif()

if(NOT EXISTS "${_MCU_ABSL_SHIM_DIR}/absl/strings/str_cat.h")
    file(WRITE "${_MCU_ABSL_SHIM_DIR}/absl/strings/str_cat.h"
"#pragma once
#include <cstdint>
#include <cstdio>
#include <string>

namespace absl {
struct Hex {
    uint64_t value;
    explicit Hex(uint64_t v) : value(v) {}
};

inline std::string StrCat(Hex h) {
    char buf[32];
    std::snprintf(buf, sizeof(buf), \"%llx\", static_cast<unsigned long long>(h.value));
    return std::string(buf);
}
}  // namespace absl
"
    )
endif()

# Upstream cpp/temperature/temperature_cache.h uses std::optional without
# including <optional>, which fails on newer libstdc++ (GCC 15+).
if(NOT EXISTS "${_MCU_ABSL_SHIM_DIR}/mcu_compat.h")
    file(WRITE "${_MCU_ABSL_SHIM_DIR}/mcu_compat.h"
"#pragma once
#include <optional>
"
    )
endif()

set(_MCU_CPP_DIR "${material_color_utilities_SOURCE_DIR}/cpp")

add_library(material_color_utilities STATIC
    "${_MCU_CPP_DIR}/blend/blend.cc"
    "${_MCU_CPP_DIR}/cam/cam.cc"
    "${_MCU_CPP_DIR}/cam/hct.cc"
    "${_MCU_CPP_DIR}/cam/hct_solver.cc"
    "${_MCU_CPP_DIR}/cam/viewing_conditions.cc"
    "${_MCU_CPP_DIR}/contrast/contrast.cc"
    "${_MCU_CPP_DIR}/dislike/dislike.cc"
    "${_MCU_CPP_DIR}/dynamiccolor/dynamic_color.cc"
    "${_MCU_CPP_DIR}/dynamiccolor/dynamic_scheme.cc"
    "${_MCU_CPP_DIR}/dynamiccolor/material_dynamic_colors.cc"
    "${_MCU_CPP_DIR}/palettes/tones.cc"
    "${_MCU_CPP_DIR}/quantize/celebi.cc"
    "${_MCU_CPP_DIR}/quantize/lab.cc"
    "${_MCU_CPP_DIR}/quantize/wsmeans.cc"
    "${_MCU_CPP_DIR}/quantize/wu.cc"
    "${_MCU_CPP_DIR}/scheme/scheme_content.cc"
    "${_MCU_CPP_DIR}/scheme/scheme_expressive.cc"
    "${_MCU_CPP_DIR}/scheme/scheme_fidelity.cc"
    "${_MCU_CPP_DIR}/scheme/scheme_fruit_salad.cc"
    "${_MCU_CPP_DIR}/scheme/scheme_monochrome.cc"
    "${_MCU_CPP_DIR}/scheme/scheme_neutral.cc"
    "${_MCU_CPP_DIR}/scheme/scheme_rainbow.cc"
    "${_MCU_CPP_DIR}/scheme/scheme_tonal_spot.cc"
    "${_MCU_CPP_DIR}/scheme/scheme_vibrant.cc"
    "${_MCU_CPP_DIR}/score/score.cc"
    "${_MCU_CPP_DIR}/temperature/temperature_cache.cc"
    "${_MCU_CPP_DIR}/utils/utils.cc"
)

target_compile_features(material_color_utilities PUBLIC cxx_std_17)

target_include_directories(material_color_utilities
    SYSTEM PUBLIC
        "${material_color_utilities_SOURCE_DIR}"
        "${_MCU_CPP_DIR}"
)

target_include_directories(material_color_utilities
    BEFORE PRIVATE
        "${_MCU_ABSL_SHIM_DIR}"
)

if(CMAKE_CXX_COMPILER_FRONTEND_VARIANT STREQUAL "MSVC")
    # Upstream cpp/cam/hct_solver.cc uses C99 compound literals `(Vec3){...}` which fail MSVC C4576
    set(_MCU_HCT_SOLVER "${_MCU_CPP_DIR}/cam/hct_solver.cc")
    file(READ "${_MCU_HCT_SOLVER}" _MCU_HCT_SOLVER_SRC)
    string(REPLACE "(Vec3){" "Vec3{" _MCU_HCT_SOLVER_SRC "${_MCU_HCT_SOLVER_SRC}")
    file(WRITE "${_MCU_HCT_SOLVER}" "${_MCU_HCT_SOLVER_SRC}")

    target_compile_definitions(material_color_utilities PRIVATE _USE_MATH_DEFINES)
    target_compile_options(material_color_utilities PRIVATE "/FI${_MCU_ABSL_SHIM_DIR}/mcu_compat.h" /W0)
else()
    target_compile_options(material_color_utilities PRIVATE -include "${_MCU_ABSL_SHIM_DIR}/mcu_compat.h")
endif()

set_target_properties(material_color_utilities PROPERTIES
    AUTOMOC OFF
    AUTOUIC OFF
    AUTORCC OFF
    CXX_CLANG_TIDY ""
    C_CLANG_TIDY ""
)
