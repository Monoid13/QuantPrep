add_library(quantcore STATIC
    include/quantcore/random.hpp
    include/quantcore/rational.hpp
    include/quantcore/arithmetic.hpp
    include/quantcore/answer_check.hpp
    include/quantcore/highlights.hpp
    include/quantcore/balloon.hpp
    include/quantcore/eighty.hpp
    include/quantcore/sequences.hpp
    include/quantcore/estimation.hpp
    include/quantcore/probability.hpp
    include/quantcore/market.hpp
    include/quantcore/etfsim.hpp
    include/quantcore/options.hpp
    include/quantcore/statistics.hpp
    include/quantcore/betting.hpp
    include/quantcore/multitask.hpp
    include/quantcore/matrix.hpp
    include/quantcore/orderbook.hpp
    include/quantcore/fermi.hpp
    include/quantcore/calendar.hpp
    include/quantcore/drill.hpp
    include/quantcore/leitner.hpp
    include/quantcore/workout.hpp
    src/rational.cpp
    src/arithmetic.cpp
    src/answer_check.cpp
    src/highlights.cpp
    src/balloon.cpp
    src/eighty.cpp
    src/sequences.cpp
    src/estimation.cpp
    src/probability.cpp
    src/market.cpp
    src/etfsim.cpp
    src/options.cpp
    src/statistics.cpp
    src/betting.cpp
    src/multitask.cpp
    src/matrix.cpp
    src/orderbook.cpp
    src/fermi.cpp
    src/calendar.cpp
    src/drill.cpp
    src/leitner.cpp
    src/workout.cpp
)

target_include_directories(quantcore PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_compile_features(quantcore PUBLIC cxx_std_17)
set_target_properties(quantcore PROPERTIES POSITION_INDEPENDENT_CODE ON)

if(MSVC)
    target_compile_options(quantcore PRIVATE /W4 /utf-8)
else()
    target_compile_options(quantcore PRIVATE -Wall -Wextra -Wpedantic)
    # Keep floating-point results identical across compilers (no fused multiply-add), so a date gives
    # the same Daily Workout everywhere.
    target_compile_options(quantcore PRIVATE -ffp-contract=off)
endif()
