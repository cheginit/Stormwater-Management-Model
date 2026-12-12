/*
 ******************************************************************************
 Project:      OWA SWMM
 Version:      5.2
 Module:       test_infil.cpp
 Description:  tests for infiltration models
 Authors:      see AUTHORS
 Copyright:    see AUTHORS
 License:      see LICENSE
 ******************************************************************************
*/


#include <boost/test/unit_test.hpp>

#include "test_solver.hpp"

#define DATA_PATH_INP_CN_TWO_STORMS "fx-hydro_cn_two_storms.inp"


BOOST_AUTO_TEST_SUITE(test_infil)

// Curve Number inter-event time advances while water stays ponded, so the soil
// recovers over the dry week and the second storm, the same as the first,
// infiltrates as much as the first over the day from its start.
BOOST_AUTO_TEST_CASE(cn_second_storm_infiltrates){
    int error, index;
    double elapsedTime = 0.0, infilDay1 = -1.0, infilDay8 = -1.0;
    SM_SubcatchStats stats;

    BOOST_REQUIRE_EQUAL(0, swmm_open(DATA_PATH_INP_CN_TWO_STORMS, DATA_PATH_RPT, DATA_PATH_OUT));
    BOOST_REQUIRE_EQUAL(0, swmm_start(0));
    BOOST_REQUIRE_EQUAL(0, swmm_getObjectIndex(SM_SUBCATCH, "S1", &index));
    do
    {
        error = swmm_step(&elapsedTime);
        BOOST_REQUIRE_EQUAL(0, swmm_getSubcatchStats(index, &stats));
        if (elapsedTime >= 1.0 - 1.0e-6 && infilDay1 < 0.0) infilDay1 = stats.infil;
        if (elapsedTime >= 8.0 - 1.0e-6 && infilDay8 < 0.0) infilDay8 = stats.infil;
    }while (elapsedTime != 0 && !error);
    BOOST_REQUIRE_EQUAL(0, error);
    BOOST_REQUIRE_EQUAL(0, swmm_getSubcatchStats(index, &stats));
    swmm_end();
    swmm_close();
    BOOST_REQUIRE_GT(infilDay1, 0.0);
    BOOST_CHECK_CLOSE(stats.infil - infilDay8, infilDay1, 2.0);
}

BOOST_AUTO_TEST_SUITE_END()
