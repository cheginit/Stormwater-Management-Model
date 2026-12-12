/*
 ******************************************************************************
 Project:      OWA SWMM
 Version:      5.2
 Module:       test_quality_balance.cpp
 Description:  tests for the pollutant mass balance
 Authors:      see AUTHORS
 Copyright:    see AUTHORS
 License:      see LICENSE
 ******************************************************************************
*/


#include <boost/test/unit_test.hpp>

#include "test_solver.hpp"

#define DATA_PATH_INP_POND_DRIES "fx-hydro_pond_dries_quality.inp"


BOOST_AUTO_TEST_SUITE(test_quality_balance)

// A pond that dries by evaporation keeps its pollutant, so the mass left in the
// dried-out unit is booked once and the quality continuity error stays small.
BOOST_AUTO_TEST_CASE(dried_out_mass_is_booked_once){
    int error;
    double elapsedTime = 0.0;
    float runoffErr, flowErr, qualErr;

    BOOST_REQUIRE_EQUAL(0, swmm_open(DATA_PATH_INP_POND_DRIES, DATA_PATH_RPT, DATA_PATH_OUT));
    BOOST_REQUIRE_EQUAL(0, swmm_start(0));
    do
    {
        error = swmm_step(&elapsedTime);
    }while (elapsedTime != 0 && !error);
    BOOST_REQUIRE_EQUAL(0, error);
    swmm_end();
    BOOST_REQUIRE_EQUAL(0, swmm_getMassBalErr(&runoffErr, &flowErr, &qualErr));
    BOOST_CHECK_SMALL(qualErr, 2.0f);
    swmm_close();
}

BOOST_AUTO_TEST_SUITE_END()
