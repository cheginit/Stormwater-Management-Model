#include <boost/test/unit_test.hpp>

#include "test_solver.hpp"

#define DATA_PATH_INP_ADVERSE_DOWN "fx-nodes_adverse_downhill.inp"
#define DATA_PATH_INP_ADVERSE_UP "fx-nodes_adverse_uphill.inp"


// Runs a model to its end; returns the start error code, then the flow
// continuity error and the maximum depth of node J1.
static int runAdverse(const char *inp, float *flowErr, double *maxDepth)
{
    int error, index;
    double elapsedTime = 0.0;
    float runoffErr, qualErr;
    SM_NodeStats stats;

    BOOST_REQUIRE_EQUAL(0, swmm_open(inp, DATA_PATH_RPT, DATA_PATH_OUT));
    error = swmm_start(0);
    if (!error)
    {
        do
        {
            error = swmm_step(&elapsedTime);
        }while (elapsedTime != 0 && !error);
        // node stats are only served while the run is open
        BOOST_REQUIRE_EQUAL(0, swmm_getObjectIndex(SM_NODE, "J1", &index));
        BOOST_REQUIRE_EQUAL(0, swmm_getNodeStats(index, &stats));
        *maxDepth = stats.maxDepth;
        swmm_end();
        BOOST_REQUIRE_EQUAL(0, swmm_getMassBalErr(&runoffErr, flowErr, &qualErr));
    }
    swmm_close();
    return error;
}


BOOST_AUTO_TEST_SUITE(test_topology)

// A conduit drawn uphill is reversed once when links are ordered, so a network
// with a pump gives the same results as its downhill-drawn twin.
BOOST_AUTO_TEST_CASE(adverse_conduit_matches_downhill_twin){
    float downErr = 0.0f, upErr = 0.0f;
    double downDepth = 0.0, upDepth = 0.0;

    BOOST_REQUIRE_EQUAL(0, runAdverse(DATA_PATH_INP_ADVERSE_DOWN, &downErr, &downDepth));
    BOOST_REQUIRE_EQUAL(0, runAdverse(DATA_PATH_INP_ADVERSE_UP, &upErr, &upDepth));
    BOOST_REQUIRE_GT(downDepth, 0.1);
    BOOST_CHECK_CLOSE(upDepth, downDepth, 1.0e-6);
    BOOST_CHECK_SMALL((double)(upErr - downErr), 1.0e-4);
}

BOOST_AUTO_TEST_SUITE_END()
