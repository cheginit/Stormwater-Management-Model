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

struct FixtureOutletExtran {
    double finalDepth;
    FixtureOutletExtran(const char *inp) : finalDepth(-1.0) {
        swmm_open(inp, DATA_PATH_RPT, DATA_PATH_OUT);
        swmm_start(0);
        int error, index;
        double elapsedTime = 0.0;
        BOOST_REQUIRE_EQUAL(0, swmm_getObjectIndex(SM_NODE, (char *)"S1", &index));
        do
        {
            error = swmm_step(&elapsedTime);
            if (!error) swmm_getNodeResult(index, SM_NODEDEPTH, &finalDepth);
        } while (elapsedTime != 0 && !error);
        BOOST_REQUIRE_EQUAL(0, error);
        swmm_end();
    }
    ~FixtureOutletExtran() { swmm_close(); }
};

struct FixtureOutletTabular : FixtureOutletExtran {
    FixtureOutletTabular() : FixtureOutletExtran("fx-dynwave_outlet_extran.inp") {}
};

struct FixtureOutletFunctional : FixtureOutletExtran {
    FixtureOutletFunctional() : FixtureOutletExtran("fx-dynwave_outlet_extran_fn.inp") {}
};

BOOST_AUTO_TEST_SUITE(test_dynwave)

// The step on which a storage unit starts to flood must book as overflow only
// the inflow left after the unit fills.
BOOST_FIXTURE_TEST_CASE(flood_onset_conserves_mass, FixtureFloodOnset){
    float runoffErr, flowErr, qualErr;

    BOOST_REQUIRE_EQUAL(0, swmm_getMassBalErr(&runoffErr, &flowErr, &qualErr));
    BOOST_CHECK_SMALL(flowErr, 0.1f);
}

// A closed storage unit drained by an outlet must empty under the EXTRAN
// surcharge method as it does under SLOT.
BOOST_FIXTURE_TEST_CASE(extran_tabular_outlet_drains_closed_storage, FixtureOutletTabular){
    float runoffErr, flowErr, qualErr;

    BOOST_REQUIRE_EQUAL(0, swmm_getMassBalErr(&runoffErr, &flowErr, &qualErr));
    BOOST_CHECK_SMALL(flowErr, 5.0f);
    BOOST_CHECK_SMALL(finalDepth, 0.01);
}

BOOST_FIXTURE_TEST_CASE(extran_functional_outlet_drains_closed_storage, FixtureOutletFunctional){
    float runoffErr, flowErr, qualErr;

    BOOST_REQUIRE_EQUAL(0, swmm_getMassBalErr(&runoffErr, &flowErr, &qualErr));
    BOOST_CHECK_SMALL(flowErr, 5.0f);
    BOOST_CHECK_SMALL(finalDepth, 0.01);
}

BOOST_AUTO_TEST_SUITE_END()
