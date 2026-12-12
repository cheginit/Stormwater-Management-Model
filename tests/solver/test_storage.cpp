/*
 ******************************************************************************
 Project:      OWA SWMM
 Version:      5.2
 Module:       test_storage.cpp
 Description:  tests for storage unit surface area and volume
 Authors:      see AUTHORS
 Copyright:    see AUTHORS
 License:      see LICENSE
 ******************************************************************************
*/


#include <boost/test/unit_test.hpp>

#include "test_solver.hpp"

#define DATA_PATH_INP_TAPERED "storage_tapered_curve.inp"


struct FixtureAfterEnd_Tapered{
    FixtureAfterEnd_Tapered() {
        swmm_open(DATA_PATH_INP_TAPERED, DATA_PATH_RPT, DATA_PATH_OUT);
        swmm_start(0);

        int error;
        double elapsedTime = 0.0;
        do
        {
            error = swmm_step(&elapsedTime);
        }while (elapsedTime != 0 && !error);
        BOOST_REQUIRE_EQUAL(0, error);
        swmm_end();
    }
    ~FixtureAfterEnd_Tapered() {
        swmm_close();
    }
};


BOOST_AUTO_TEST_SUITE(test_storage_curve)

// Past the end of a curve whose area shrinks, the surface area must follow the
// extrapolation the volume uses, or flow routing loses mass.
BOOST_FIXTURE_TEST_CASE(tapered_curve_conserves_mass, FixtureAfterEnd_Tapered){
    float runoffErr, flowErr, qualErr;

    BOOST_REQUIRE_EQUAL(0, swmm_getMassBalErr(&runoffErr, &flowErr, &qualErr));
    BOOST_CHECK_SMALL(flowErr, 0.1f);
}

BOOST_AUTO_TEST_SUITE_END()
