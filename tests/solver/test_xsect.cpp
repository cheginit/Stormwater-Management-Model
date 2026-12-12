/*
 ******************************************************************************
 Project:      OWA SWMM
 Version:      5.2
 Module:       test_xsect.cpp
 Description:  tests for cross section geometry
 Authors:      see AUTHORS
 Copyright:    see AUTHORS
 License:      see LICENSE
 ******************************************************************************
*/


#include <boost/test/unit_test.hpp>

#include "test_solver.hpp"

#define DATA_PATH_INP_RECT_ROUND "fx-xsect_rect_round.inp"


// Runs a model to its end and returns the final depth in conduit C1.
double finalDepthC1(const char *inp)
{
    int error, index;
    double elapsedTime = 0.0, depth = 0.0;

    BOOST_REQUIRE_EQUAL(0, swmm_open(inp, DATA_PATH_RPT, DATA_PATH_OUT));
    BOOST_REQUIRE_EQUAL(0, swmm_start(0));
    do
    {
        error = swmm_step(&elapsedTime);
    }while (elapsedTime != 0 && !error);
    BOOST_REQUIRE_EQUAL(0, error);
    BOOST_REQUIRE_EQUAL(0, swmm_getObjectIndex(SM_LINK, "C1", &index));
    BOOST_REQUIRE_EQUAL(0, swmm_getLinkResult(index, SM_LINKDEPTH, &depth));
    swmm_end();
    swmm_close();
    return depth;
}


BOOST_AUTO_TEST_SUITE(test_xsect)

// 1.3859 cfs is the Manning flow of a 1 ft radius circular segment 0.5 ft
// deep at slope 0.002 and n 0.013, so a RECT_ROUND bottom of that radius
// carries it at 0.5 ft.
BOOST_AUTO_TEST_CASE(rect_round_circular_bottom_hydraulic_radius){
    BOOST_CHECK_CLOSE(finalDepthC1(DATA_PATH_INP_RECT_ROUND), 0.5, 2.0);
}

BOOST_AUTO_TEST_SUITE_END()
