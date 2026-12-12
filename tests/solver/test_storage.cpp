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
#define DATA_PATH_INP_OFFSET "fx-storage_offset_curve.inp"
#define DATA_PATH_INP_BARRELS "fx-storage_barrel_seepage.inp"
#define DATA_PATH_INP_ONE_ENTRY "fx-storage_one_entry_curve.inp"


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


struct FixtureAfterEnd_Offset{
    FixtureAfterEnd_Offset() {
        swmm_open(DATA_PATH_INP_OFFSET, DATA_PATH_RPT, DATA_PATH_OUT);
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
    ~FixtureAfterEnd_Offset() {
        swmm_close();
    }
};

struct FixtureAfterEnd_OneEntry{
    FixtureAfterEnd_OneEntry() {
        swmm_open(DATA_PATH_INP_ONE_ENTRY, DATA_PATH_RPT, DATA_PATH_OUT);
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
    ~FixtureAfterEnd_OneEntry() {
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

// A curve whose first depth is 2 ft (100 ft2) holds the triangle below it. Past
// 2 ft the area is 100 + 50 (d - 2) ft2, so the volume is
// 100 + 100 (d - 2) + 25 (d - 2)^2 ft3.
BOOST_FIXTURE_TEST_CASE(offset_curve_volume, FixtureAfterEnd_Offset){
    int index;
    double depth, vol;

    BOOST_REQUIRE_EQUAL(0, swmm_getObjectIndex(SM_NODE, const_cast<char *>("S"), &index));
    BOOST_REQUIRE_EQUAL(0, swmm_getNodeResult(index, SM_NODEDEPTH, &depth));
    BOOST_REQUIRE_EQUAL(0, swmm_getNodeResult(index, SM_NODEVOL, &vol));
    BOOST_REQUIRE_GT(depth, 2.0);
    BOOST_CHECK_CLOSE(vol, 100.0 + 100.0 * (depth - 2.0) + 25.0 * (depth - 2.0) * (depth - 2.0), 0.01);
}

// Filling through the curve's first depth must conserve mass.
BOOST_FIXTURE_TEST_CASE(offset_curve_conserves_mass, FixtureAfterEnd_Offset){
    float runoffErr, flowErr, qualErr;

    BOOST_REQUIRE_EQUAL(0, swmm_getMassBalErr(&runoffErr, &flowErr, &qualErr));
    BOOST_CHECK_SMALL(flowErr, 0.1f);
}

// A one-entry curve is a constant area at every depth: 100 ft2 stores
// 100 ft3 per foot, and the depth recovered from the volume matches.
BOOST_FIXTURE_TEST_CASE(one_entry_curve_volume, FixtureAfterEnd_OneEntry){
    int index;
    double depth, vol;
    float runoffErr, flowErr, qualErr;

    BOOST_REQUIRE_EQUAL(0, swmm_getObjectIndex(SM_NODE, const_cast<char *>("S"), &index));
    BOOST_REQUIRE_EQUAL(0, swmm_getNodeResult(index, SM_NODEDEPTH, &depth));
    BOOST_REQUIRE_EQUAL(0, swmm_getNodeResult(index, SM_NODEVOL, &vol));
    BOOST_REQUIRE_GT(depth, 2.0);
    BOOST_CHECK_CLOSE(vol, 100.0 * depth, 0.01);
    BOOST_REQUIRE_EQUAL(0, swmm_getMassBalErr(&runoffErr, &flowErr, &qualErr));
    BOOST_CHECK_SMALL(flowErr, 0.1f);
}

// Barrels share the load alike: once the flow settles, two barrels carrying
// twice the inflow of one barrel hold twice its volume, however large the
// seepage loss.
BOOST_AUTO_TEST_CASE(barrel_seepage_scales_with_barrels){
    int c1, c2, error;
    double elapsedTime = 0.0, v1, v2;

    BOOST_REQUIRE_EQUAL(0, swmm_open(DATA_PATH_INP_BARRELS, DATA_PATH_RPT, DATA_PATH_OUT));
    BOOST_REQUIRE_EQUAL(0, swmm_start(0));
    BOOST_REQUIRE_EQUAL(0, swmm_getObjectIndex(SM_LINK, const_cast<char *>("C1"), &c1));
    BOOST_REQUIRE_EQUAL(0, swmm_getObjectIndex(SM_LINK, const_cast<char *>("C2"), &c2));
    do
    {
        error = swmm_step(&elapsedTime);
        if (elapsedTime != 0)
        {
            BOOST_REQUIRE_EQUAL(0, swmm_getLinkResult(c1, SM_LINKVOL, &v1));
            BOOST_REQUIRE_EQUAL(0, swmm_getLinkResult(c2, SM_LINKVOL, &v2));
        }
    }while (elapsedTime != 0 && !error);
    BOOST_REQUIRE_EQUAL(0, error);
    swmm_end();
    swmm_close();
    BOOST_REQUIRE_GT(v1, 0.0);
    BOOST_CHECK_CLOSE(v2, 2.0 * v1, 0.1);
}

BOOST_AUTO_TEST_SUITE_END()
