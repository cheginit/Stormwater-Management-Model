/*
 ******************************************************************************
 Project:      OWA SWMM
 Module:       test_snow.cpp
 Description:  tests for the snow pack
 ******************************************************************************
*/

#include <boost/test/unit_test.hpp>

#include <cmath>

#include "test_solver.hpp"

extern "C" {
    extern int fill_malloc_on;
    int fill_malloc_supported(void);
}

#define DATA_PATH_INP_SNOW_ZERO_AREA "fx-snow_zero_area.inp"

// Runs the model and returns its runoff continuity error.
static float runoffError(void)
{
    float runoffErr, flowErr, qualErr;
    BOOST_REQUIRE_EQUAL(0, swmm_open(DATA_PATH_INP_SNOW_ZERO_AREA, DATA_PATH_RPT, DATA_PATH_OUT));
    BOOST_REQUIRE_EQUAL(0, swmm_start(0));
    double elapsedTime = 0.0;
    int error;
    do
    {
        error = swmm_step(&elapsedTime);
    } while (elapsedTime != 0 && !error);
    BOOST_REQUIRE_EQUAL(0, error);
    swmm_end();
    BOOST_REQUIRE_EQUAL(0, swmm_getMassBalErr(&runoffErr, &flowErr, &qualErr));
    swmm_close();
    return runoffErr;
}

BOOST_AUTO_TEST_SUITE(test_snow)

// A zero-area snow surface reads its melt value every step, so the value must
// start at zero: with every new heap block filled with NaN the run must match
// a run on clean memory.
BOOST_AUTO_TEST_CASE(zero_area_surface_starts_without_melt){
    if (!fill_malloc_supported())
    {
        BOOST_TEST_MESSAGE("skipped: filling malloc blocks needs glibc");
        return;
    }
    float clean = runoffError();
    fill_malloc_on = 1;
    float filled = runoffError();
    fill_malloc_on = 0;
    BOOST_CHECK(std::isfinite(filled));
    BOOST_CHECK_CLOSE(filled, clean, 1.0e-4);
}

BOOST_AUTO_TEST_SUITE_END()
