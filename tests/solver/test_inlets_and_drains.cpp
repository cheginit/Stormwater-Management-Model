/*
 ******************************************************************************
 Project:      OWA SWMM
 Version:      5.2.3
 Module:       test_inlets_and_drains.cpp
 Description:  tests for SWMM inlets and drains API functions
 Authors:      see AUTHORS
 Copyright:    see AUTHORS
 License:      see LICENSE
 Last Updated: 3/27/2023
 ******************************************************************************
*/

#include <fstream>
#include <sstream>

#include <boost/test/unit_test.hpp>

#include "test_solver.hpp"


#define ERR_NONE 0

BOOST_AUTO_TEST_SUITE(test_toolkitapi_inlets_and_drains)

// Street velocity exceeds the P_BAR-50x100 splash-over velocity but not the
// P_BAR-50 one, so the P_BAR-50x100 grate captures less of the same flow.
BOOST_AUTO_TEST_CASE(grate_type_matched_exactly){
    int st1, st2;
    double elapsedTime = 0.0, q50 = 0.0, q50x100 = 0.0;

    BOOST_REQUIRE_EQUAL(0, swmm_open("fx-inlet_grate_types.inp", DATA_PATH_RPT, DATA_PATH_OUT));
    BOOST_REQUIRE_EQUAL(0, swmm_start(0));
    BOOST_REQUIRE_EQUAL(0, swmm_getObjectIndex(SM_LINK, const_cast<char *>("ST1"), &st1));
    BOOST_REQUIRE_EQUAL(0, swmm_getObjectIndex(SM_LINK, const_cast<char *>("ST2"), &st2));
    do
    {
        BOOST_REQUIRE_EQUAL(0, swmm_step(&elapsedTime));
        if (elapsedTime != 0)
        {
            BOOST_REQUIRE_EQUAL(0, swmm_getInletResult(st1, SM_INLETFLOWCAPTURE, &q50));
            BOOST_REQUIRE_EQUAL(0, swmm_getInletResult(st2, SM_INLETFLOWCAPTURE, &q50x100));
        }
    }while (elapsedTime != 0);
    swmm_end();
    swmm_close();
    BOOST_REQUIRE_GT(q50x100, 0.0);
    BOOST_CHECK_LT(q50x100, 0.95 * q50);
}


BOOST_FIXTURE_TEST_CASE(getset_inlet_params, FixtureBeforeStep_Inlets){
    int error, link_ind;
    double value;
    char id[] = "Street1";

    error = swmm_getObjectIndex(SM_LINK, id, &link_ind);
    BOOST_REQUIRE(error == ERR_NONE);

    // test num inlets getter
    error = swmm_getInletParam(link_ind, SM_INLETNUMINLETS, &value);
    BOOST_REQUIRE(error == ERR_NONE);
    BOOST_CHECK_SMALL(value - 1.0, 0.0001);

    // test clogging factor getter
    error = swmm_getInletParam(link_ind, SM_INLETCLOGFACTOR, &value);
    BOOST_REQUIRE(error == ERR_NONE);
    BOOST_CHECK_SMALL(value - 50.0, 0.0001);

    // test clogging factor setter
    error = swmm_setInletParam(link_ind, SM_INLETCLOGFACTOR, 78.0);
    BOOST_REQUIRE(error == ERR_NONE);
    error = swmm_getInletParam(link_ind, SM_INLETCLOGFACTOR, &value);
    BOOST_REQUIRE(error == ERR_NONE);
    BOOST_CHECK_SMALL(value - 78.0, 0.0001);

     // test flow limit getter
    error = swmm_getInletParam(link_ind, SM_INLETFLOWLIMIT, &value);
    BOOST_REQUIRE(error == ERR_NONE);
    BOOST_CHECK_SMALL(value - 2.2, 0.0001);

    // test flow limit setter
    error = swmm_setInletParam(link_ind, SM_INLETFLOWLIMIT, 5.8);
    BOOST_REQUIRE(error == ERR_NONE);
    error = swmm_getInletParam(link_ind, SM_INLETFLOWLIMIT, &value);
    BOOST_REQUIRE(error == ERR_NONE);
    BOOST_CHECK_SMALL(value - 5.8, 0.0001);

    // test local depression height getter
    error = swmm_getInletParam(link_ind, SM_INLETLOCALDEPRESS, &value);
    BOOST_REQUIRE(error == ERR_NONE);
    BOOST_CHECK_SMALL(value - 0.5, 0.0001);

    // test local depression width getter
    error = swmm_getInletParam(link_ind, SM_INLETLOCALWIDTH, &value);
    BOOST_REQUIRE(error == ERR_NONE);
    BOOST_CHECK_SMALL(value - 2.0, 0.0001);

}

// An unknown placement keyword is reported as one; under AddressSanitizer an
// unterminated keyword list fails here with a global-buffer-overflow.
BOOST_AUTO_TEST_CASE(unknown_placement_keyword){
    BOOST_CHECK_EQUAL(200, swmm_open("fx-inlet_placement_unknown.inp", DATA_PATH_RPT, DATA_PATH_OUT));
    swmm_close();

    std::ifstream rpt(DATA_PATH_RPT);
    std::stringstream text;
    text << rpt.rdbuf();
    BOOST_CHECK(text.str().find("ERROR 205: invalid keyword BOGUS") != std::string::npos);
}

BOOST_FIXTURE_TEST_CASE(get_result_during_sim, FixtureBeforeStep_Inlets){
    int error, step_ind;
    int lnk_ind;
    double val;
    double elapsedTime = 0.0;

    char lnkid[] = "Street1";

    error = swmm_getObjectIndex(SM_LINK, lnkid, &lnk_ind);
    BOOST_REQUIRE(error == ERR_NONE);

    step_ind = 0;

    do
    {
        error = swmm_step(&elapsedTime);

        if (step_ind == 250) // peak flow in Street1
        {
            // test inlet flow factor getter
            error = swmm_getInletResult(lnk_ind, SM_INLETFLOWFACTOR, &val);
            BOOST_REQUIRE(error == ERR_NONE);
            BOOST_CHECK_SMALL(val - 0.0118, 0.0001);

            // test inlet flow capture getter
            error = swmm_getInletResult(lnk_ind, SM_INLETFLOWCAPTURE, &val);
            BOOST_REQUIRE(error == ERR_NONE);
            BOOST_CHECK_SMALL(val - 3.3864, 0.0001);

            // test inlet backflow getter
            error = swmm_getInletResult(lnk_ind, SM_INLETBACKFLOW, &val);
            BOOST_REQUIRE(error == ERR_NONE);
            BOOST_CHECK_SMALL(val - 2.5670, 0.0001);

            // test inlet backflow ratio getter
            error = swmm_getInletResult(lnk_ind, SM_INLETBACKFLOWRATIO, &val);
            BOOST_REQUIRE(error == ERR_NONE);
            BOOST_CHECK_SMALL(val - 1.0, 0.0001);
        }

        step_ind+=1;
    }while (elapsedTime != 0 && !error);
    // BOOST_REQUIRE(error == 1);
    swmm_end();
}

// Street ST1 ends at outfall B1 and its grate captures to outfall C1: B1
// discharges only the bypassed flow, so the two outfalls carry the inflow
// once, and only that bypassed flow is routed from B1 onto subcatchment S1.
struct BypassRun { double vB1, vC1, exInflow, runon; float flowErr; };

static BypassRun runBypassAtOutfall(const char *inp){
    int b1, c1, s1;
    double elapsedTime = 0.0;
    float runoffErr, qualErr;
    SM_RoutingTotals totals;
    SM_SubcatchStats s1Stats;
    BypassRun r;

    BOOST_REQUIRE_EQUAL(0, swmm_open(inp, DATA_PATH_RPT, DATA_PATH_OUT));
    BOOST_REQUIRE_EQUAL(0, swmm_start(0));
    BOOST_REQUIRE_EQUAL(0, swmm_getObjectIndex(SM_NODE, const_cast<char *>("B1"), &b1));
    BOOST_REQUIRE_EQUAL(0, swmm_getObjectIndex(SM_NODE, const_cast<char *>("C1"), &c1));
    BOOST_REQUIRE_EQUAL(0, swmm_getObjectIndex(SM_SUBCATCH, const_cast<char *>("S1"), &s1));
    do
    {
        BOOST_REQUIRE_EQUAL(0, swmm_step(&elapsedTime));
    }while (elapsedTime != 0);
    BOOST_REQUIRE_EQUAL(0, swmm_getNodeTotalInflow(b1, &r.vB1));
    BOOST_REQUIRE_EQUAL(0, swmm_getNodeTotalInflow(c1, &r.vC1));
    BOOST_REQUIRE_EQUAL(0, swmm_getSystemRoutingTotals(&totals));
    BOOST_REQUIRE_EQUAL(0, swmm_getSubcatchStats(s1, &s1Stats));
    swmm_end();
    BOOST_REQUIRE_EQUAL(0, swmm_getMassBalErr(&runoffErr, &r.flowErr, &qualErr));
    BOOST_REQUIRE_EQUAL(0, swmm_report());
    swmm_close();
    r.exInflow = totals.exInflow;
    r.runon = s1Stats.runon;
    return r;
}

BOOST_AUTO_TEST_CASE(inlet_bypass_at_outfall){
    BypassRun r = runBypassAtOutfall("fx-inlet_outfall_bypass.inp");

    BOOST_REQUIRE_GT(r.vB1, 0.0);
    BOOST_REQUIRE_GT(r.vC1, 0.0);
    BOOST_CHECK_CLOSE(r.vB1 + r.vC1, r.exInflow, 1.0);
    BOOST_CHECK_SMALL(r.flowErr, 1.0f);
    // runon lags B1's discharge by one 5-minute runoff step, 9% of it here
    BOOST_CHECK_GT(r.runon, 0.85 * r.vB1);
    BOOST_CHECK_LE(r.runon, r.vB1);
}

// Skipped steady-state steps reuse the last step's node flows, so B1 must
// discharge the same bypassed flow whether or not steps are skipped.
BOOST_AUTO_TEST_CASE(inlet_bypass_at_outfall_skip_steady){
    BypassRun routed = runBypassAtOutfall("fx-inlet_outfall_bypass.inp");
    BypassRun skipped = runBypassAtOutfall("fx-inlet_outfall_bypass_skip.inp");

    // the skipped run's report must show steps were skipped
    double steadyPct = 0.0;
    std::string line, key = "% of Time in Steady State   :";
    std::ifstream rpt(DATA_PATH_RPT);
    while (std::getline(rpt, line))
    {
        size_t at = line.find(key);
        if (at != std::string::npos)
            std::istringstream(line.substr(at + key.size())) >> steadyPct;
    }
    BOOST_REQUIRE_GT(steadyPct, 50.0);

    BOOST_CHECK_CLOSE(skipped.vB1 + skipped.vC1, skipped.exInflow, 1.0);
    BOOST_CHECK_CLOSE(skipped.vB1, routed.vB1, 5.0);
}


BOOST_AUTO_TEST_SUITE_END()
