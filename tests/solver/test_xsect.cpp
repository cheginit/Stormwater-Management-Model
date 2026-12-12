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
#define DATA_PATH_INP_FORCE_MAIN "fx-xsect_force_main.inp"
#define DATA_PATH_INP_CULVERT_MITERED "fx-xsect_culvert_mitered.inp"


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


// Runs a model to its end and returns the maximum flow in conduits C1 and C2.
void maxFlows(const char *inp, double flow[2])
{
    int error, index;
    double elapsedTime = 0.0;
    SM_LinkStats stats;
    char id[3] = "C1";

    BOOST_REQUIRE_EQUAL(0, swmm_open(inp, DATA_PATH_RPT, DATA_PATH_OUT));
    BOOST_REQUIRE_EQUAL(0, swmm_start(0));
    do
    {
        error = swmm_step(&elapsedTime);
    }while (elapsedTime != 0 && !error);
    BOOST_REQUIRE_EQUAL(0, error);
    for (int i = 0; i < 2; i++)
    {
        id[1] = '1' + i;
        BOOST_REQUIRE_EQUAL(0, swmm_getObjectIndex(SM_LINK, id, &index));
        BOOST_REQUIRE_EQUAL(0, swmm_getLinkStats(index, &stats));
        flow[i] = stats.maxFlow;
    }
    swmm_end();
    swmm_close();
}


BOOST_AUTO_TEST_SUITE(test_xsect)

// 1.3859 cfs is the Manning flow of a 1 ft radius circular segment 0.5 ft
// deep at slope 0.002 and n 0.013, so a RECT_ROUND bottom of that radius
// carries it at 0.5 ft.
BOOST_AUTO_TEST_CASE(rect_round_circular_bottom_hydraulic_radius){
    BOOST_CHECK_CLOSE(finalDepthC1(DATA_PATH_INP_RECT_ROUND), 0.5, 2.0);
}

// With kinematic wave routing a force main is a Manning pipe, so it carries
// the same full flow as a circular conduit of equal size, slope, and n.
BOOST_AUTO_TEST_CASE(force_main_full_flow_matches_circular){
    double flow[2];

    maxFlows(DATA_PATH_INP_FORCE_MAIN, flow);
    BOOST_CHECK_CLOSE(flow[1], flow[0], 1.0);
}

// FHWA HDS-5 submerged inlet control: HW/D = c (Q/(A sqrt(D)))^2 + Y + Ks S,
// with Ks = +0.7 for mitered inlets. For code 5 (c = 0.0463, Y = 0.75), a 2 ft
// pipe, HW = 5 ft, and S = 0.05, Q = 27.04 cfs.
BOOST_AUTO_TEST_CASE(mitered_culvert_inlet_control_flow){
    int error, index;
    double elapsedTime = 0.0;
    SM_LinkStats stats;

    BOOST_REQUIRE_EQUAL(0, swmm_open(DATA_PATH_INP_CULVERT_MITERED, DATA_PATH_RPT, DATA_PATH_OUT));
    BOOST_REQUIRE_EQUAL(0, swmm_start(0));
    do
    {
        error = swmm_step(&elapsedTime);
    }while (elapsedTime != 0 && !error);
    BOOST_REQUIRE_EQUAL(0, error);
    BOOST_REQUIRE_EQUAL(0, swmm_getObjectIndex(SM_LINK, "C1", &index));
    BOOST_REQUIRE_EQUAL(0, swmm_getLinkStats(index, &stats));
    BOOST_CHECK_CLOSE(stats.maxFlow, 27.04, 0.5);
    swmm_end();
    swmm_close();
}

BOOST_AUTO_TEST_SUITE_END()
