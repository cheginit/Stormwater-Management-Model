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
#define DATA_PATH_INP_TRANSECT_ONE "transect_one_section.inp"
#define DATA_PATH_INP_TRANSECT_TRAILING "transect_trailing_header.inp"
#define DATA_PATH_INP_TRANSECT_SPLIT "transect_split_sections.inp"
#define DATA_PATH_INP_TRANSECT_EXPLICIT_N "transect_explicit_n.inp"
#define DATA_PATH_INP_TRANSECT_INHERITED_N "transect_inherited_n.inp"


// Runs a model to its end and returns the maximum velocity in conduits C1 and C2.
void maxVelocities(const char *inp, double veloc[2])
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
        veloc[i] = stats.maxVeloc;
    }
    swmm_end();
    swmm_close();
}


BOOST_AUTO_TEST_SUITE(test_transect)

// The last transect gets its roughness and geometry even when no section
// header follows [TRANSECTS].
BOOST_AUTO_TEST_CASE(transects_end_the_file){
    int error = swmm_open(DATA_PATH_INP_TRANSECT_LAST, DATA_PATH_RPT, DATA_PATH_OUT);
    BOOST_CHECK_EQUAL(0, error);
    swmm_close();
}

// An empty [TRANSECTS] after the last one finishes its transects once, so they
// keep the meander-adjusted roughness they get without it.
BOOST_AUTO_TEST_CASE(trailing_header_matches_one_section){
    double one[2], trailing[2];

    maxVelocities(DATA_PATH_INP_TRANSECT_ONE, one);
    maxVelocities(DATA_PATH_INP_TRANSECT_TRAILING, trailing);
    BOOST_CHECK_CLOSE(trailing[0], one[0], 1.0e-6);
    BOOST_CHECK_CLOSE(trailing[1], one[1], 1.0e-6);
}

// Transects split over [TRANSECTS] sections get the same geometry and roughness
// as in one section.
BOOST_AUTO_TEST_CASE(split_sections_match_one_section){
    double one[2], split[2];

    maxVelocities(DATA_PATH_INP_TRANSECT_ONE, one);
    maxVelocities(DATA_PATH_INP_TRANSECT_SPLIT, split);
    BOOST_CHECK_CLOSE(split[0], one[0], 1.0e-6);
    BOOST_CHECK_CLOSE(split[1], one[1], 1.0e-6);
}

// An NC line of zeros after a meandering transect keeps the roughness its NC
// line gave, before the meander adjustment.
BOOST_AUTO_TEST_CASE(zero_nc_keeps_unadjusted_roughness){
    double explicitN[2], inheritedN[2];

    maxVelocities(DATA_PATH_INP_TRANSECT_EXPLICIT_N, explicitN);
    maxVelocities(DATA_PATH_INP_TRANSECT_INHERITED_N, inheritedN);
    BOOST_CHECK_CLOSE(inheritedN[1], explicitN[1], 1.0e-6);
}

BOOST_AUTO_TEST_SUITE_END()
