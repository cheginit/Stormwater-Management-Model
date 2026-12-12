/*
 ******************************************************************************
 Project:      OWA SWMM
 Module:       test_dynwave.cpp
 Description:  tests for dynamic wave node bookkeeping and outlet links
 ******************************************************************************
*/

#include <boost/test/unit_test.hpp>

#include "test_solver.hpp"

// Runs the model to the end and keeps the project open for queries.
struct FixtureDynwaveRun {
    FixtureDynwaveRun(const char *inp) {
        swmm_open(inp, DATA_PATH_RPT, DATA_PATH_OUT);
        swmm_start(0);
        int error;
        double elapsedTime = 0.0;
        do
        {
            error = swmm_step(&elapsedTime);
        } while (elapsedTime != 0 && !error);
        BOOST_REQUIRE_EQUAL(0, error);
        swmm_end();
    }
    ~FixtureDynwaveRun() { swmm_close(); }
};

struct FixtureFloodOnset : FixtureDynwaveRun {
    FixtureFloodOnset() : FixtureDynwaveRun("fx-dynwave_flood_onset.inp") {}
};

BOOST_AUTO_TEST_SUITE(test_dynwave)

// The step on which a storage unit starts to flood must book as overflow only
// the inflow left after the unit fills.
BOOST_FIXTURE_TEST_CASE(flood_onset_conserves_mass, FixtureFloodOnset){
    float runoffErr, flowErr, qualErr;

    BOOST_REQUIRE_EQUAL(0, swmm_getMassBalErr(&runoffErr, &flowErr, &qualErr));
    BOOST_CHECK_SMALL(flowErr, 0.1f);
}

BOOST_AUTO_TEST_SUITE_END()
