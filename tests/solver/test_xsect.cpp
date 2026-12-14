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


#include <cmath>
#include <fstream>
#include <sstream>
#include <string>

#include <boost/test/unit_test.hpp>

#include "test_solver.hpp"

#define DATA_PATH_INP_RECT_ROUND "fx-xsect_rect_round.inp"
#define DATA_PATH_INP_FORCE_MAIN "fx-xsect_force_main.inp"
#define DATA_PATH_INP_CULVERT_MITERED "fx-xsect_culvert_mitered.inp"
#define DATA_PATH_INP_ARCH "fx-xsect_arch.inp"


// Reads a conduit's full area and hydraulic radius from the report's Cross Section Summary.
void reportedFullSection(const char *conduit, double *area, double *radius)
{
    std::ifstream rpt(DATA_PATH_RPT);
    std::string line, id, shape;
    double depth;
    bool inSummary = false;

    while (std::getline(rpt, line))
    {
        if (line.find("Cross Section Summary") != std::string::npos) inSummary = true;
        std::istringstream fields(line);
        if (inSummary && fields >> id >> shape >> depth >> *area >> *radius && id == conduit)
            return;
    }
    BOOST_FAIL("conduit missing from the Cross Section Summary");
}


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

BOOST_AUTO_TEST_CASE(arch_full_hydraulic_radius){
    // Concrete sizes 1-17 as tabulated, then the published radii of the steel pipe-arch
    // (18-44) and structural plate (45-102) sizes in the NCSPA pipe-arch tables.
    const double published[102] = {
        0.25, 0.30, 0.36, 0.45, 0.56, 0.68, 0.80, 0.90, 1.01, 1.13, 1.35, 1.57, 1.77,
        1.92, 2.17, 2.42, 2.65,
        0.280, 0.340, 0.400, 0.462, 0.573, 0.690, 0.810, 0.924, 1.040, 1.153, 1.268, 1.380,
        0.672, 0.775, 0.990, 1.104, 1.230, 1.343, 1.454, 1.573, 1.683, 1.800, 1.911, 2.031,
        2.141, 2.259, 2.373,
        1.29, 1.35, 1.39, 1.45, 1.51, 1.55, 1.61, 1.67, 1.71, 1.77, 1.81, 1.87, 1.93, 1.97,
        2.01, 2.07, 2.11, 2.17, 2.23, 2.26, 2.32, 2.38, 2.44, 2.48, 2.52, 2.57, 2.63, 2.67,
        2.71, 2.77, 2.83, 2.89, 2.92, 2.98,
        2.68, 2.74, 2.78, 2.83, 2.90, 2.94, 2.98, 3.04, 3.10, 3.14, 3.20, 3.24, 3.30, 3.36,
        3.40, 3.45, 3.50, 3.56, 3.59, 3.65, 3.71, 3.77, 3.81, 3.87};
    const double pi = 3.141592653589793;
    double area, radius;
    std::string conduit;

    BOOST_REQUIRE_EQUAL(0, swmm_run(DATA_PATH_INP_ARCH, DATA_PATH_RPT, DATA_PATH_OUT));
    // The report prints two decimals.
    for (int code = 1; code <= 102; code++)
    {
        conduit = "A" + std::to_string(code);
        reportedFullSection(conduit.c_str(), &area, &radius);
        BOOST_CHECK_SMALL(radius - published[code - 1], 0.0051);
    }
    // A custom arch with the rise and span of code 18: its area over the arch shape's
    // perimeter, below sqrt(A / 4 pi), the radius of a circle of the same area.
    reportedFullSection("CX", &area, &radius);
    BOOST_CHECK_SMALL(radius - 0.30, 0.0051);
    BOOST_CHECK_LE(radius, std::sqrt(area / (4.0 * pi)));
}

BOOST_AUTO_TEST_SUITE_END()
