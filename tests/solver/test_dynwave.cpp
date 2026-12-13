/*
 ******************************************************************************
 Project:      OWA SWMM
 Module:       test_dynwave.cpp
 Description:  tests for dynamic wave node bookkeeping and outlet links
 ******************************************************************************
*/

#include <boost/test/unit_test.hpp>

#include <fstream>
#include <string>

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

struct FixtureNoLinks : FixtureDynwaveRun {
    FixtureNoLinks() : FixtureDynwaveRun("fx-routing_no_links.inp") {}
};

struct FixtureOutletFlat : FixtureOutletExtran {
    FixtureOutletFlat() : FixtureOutletExtran("fx-dynwave_outlet_extran_flat.inp") {}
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

// A storage unit with no links still routes its inflow and seepage.
BOOST_FIXTURE_TEST_CASE(model_without_links_routes_flow, FixtureNoLinks){
    float runoffErr, flowErr, qualErr;

    BOOST_REQUIRE_EQUAL(0, swmm_getMassBalErr(&runoffErr, &flowErr, &qualErr));
    BOOST_CHECK_SMALL(flowErr, 1.0f);
}

// An outlet rating flat at the surcharged head gives no head response, so the
// storage unit's depth follows its volume and the unit drains.
BOOST_FIXTURE_TEST_CASE(extran_flat_outlet_drains_closed_storage, FixtureOutletFlat){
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

// Returns the lines of the report table titled `title`.
static std::string reportTable(const char *title)
{
    std::ifstream rpt(DATA_PATH_RPT);
    std::string line, table;
    bool inTable = false;
    while (std::getline(rpt, line))
    {
        if (line.find(title) != std::string::npos)
        {
            inTable = true;
            std::getline(rpt, line);  // closing asterisk rule
            continue;
        }
        if (inTable && line.find_first_not_of(" \t\r") == std::string::npos) break;
        if (inTable) table += line + "\n";
    }
    return table;
}

// The nonconverging-nodes table lists nodes that are checked for convergence,
// including node 0, and no outfall.
BOOST_AUTO_TEST_CASE(nonconverging_table_skips_outfalls_and_keeps_node_zero){
    BOOST_REQUIRE_EQUAL(0, swmm_run("fx-dynwave_nonconverge.inp", DATA_PATH_RPT, DATA_PATH_OUT));

    std::string table = reportTable("Most Frequent Nonconverging Nodes");
    BOOST_CHECK(table.find("Node J1") != std::string::npos);
    BOOST_CHECK(table.find("Node O1") == std::string::npos);
}

// Link 0 (C1) turns its flow at most steps, so the flow instability table
// lists it.
BOOST_AUTO_TEST_CASE(flow_instability_table_keeps_link_zero){
    BOOST_REQUIRE_EQUAL(0, swmm_run("fx-dynwave_nonconverge.inp", DATA_PATH_RPT, DATA_PATH_OUT));

    std::string table = reportTable("Highest Flow Instability Indexes");
    BOOST_CHECK(table.find("Link C1") != std::string::npos);
    BOOST_CHECK(table.find("All links are stable.") == std::string::npos);
}

BOOST_AUTO_TEST_SUITE_END()
