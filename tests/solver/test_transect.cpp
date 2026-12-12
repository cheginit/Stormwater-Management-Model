/*
 ******************************************************************************
 Project:      OWA SWMM
 Version:      5.2
 Module:       test_transect.cpp
 Description:  tests for reading irregular cross-section transects
 Authors:      see AUTHORS
 Copyright:    see AUTHORS
 License:      see LICENSE
 ******************************************************************************
*/


#include <boost/test/unit_test.hpp>

#include "test_solver.hpp"

#define DATA_PATH_INP_TRANSECT_LAST "transect_last_section.inp"


BOOST_AUTO_TEST_SUITE(test_transect)

// The last transect gets its roughness and geometry even when no section
// header follows [TRANSECTS].
BOOST_AUTO_TEST_CASE(transects_end_the_file){
    int error = swmm_open(DATA_PATH_INP_TRANSECT_LAST, DATA_PATH_RPT, DATA_PATH_OUT);
    BOOST_CHECK_EQUAL(0, error);
    swmm_close();
}

BOOST_AUTO_TEST_SUITE_END()
