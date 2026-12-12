/*
 ******************************************************************************
 Project:      OWA SWMM
 Version:      5.2
 Module:       test_dynwave_step.cpp
 Description:  tests for the dynamic wave variable routing step
 Authors:      see AUTHORS
 Copyright:    see AUTHORS
 License:      see LICENSE
 ******************************************************************************
*/


#include <algorithm>

#include <boost/test/unit_test.hpp>

#include "test_solver.hpp"

#define DATA_PATH_INP_SLOT_CHAIN "fx-slotstep_surcharged_chain.inp"


struct FixtureAfterEnd_SlotChain{
    double j1MaxDepth = 0.0;
    double maxFlow = 0.0;
    double linkCriticalShare = 0.0;
    double avgStep = 0.0;
    float runoffErr = 0.0f, flowErr = 0.0f, qualErr = 0.0f;

    FixtureAfterEnd_SlotChain() {
        int error, index, steps = 0;
        double elapsedTime = 0.0;
        SM_NodeStats nodeStats;
        SM_LinkStats linkStats;
        char id[3] = "J1";

        BOOST_REQUIRE_EQUAL(0, swmm_open(DATA_PATH_INP_SLOT_CHAIN, DATA_PATH_RPT, DATA_PATH_OUT));
        BOOST_REQUIRE_EQUAL(0, swmm_start(0));
        do
        {
            error = swmm_step(&elapsedTime);
            steps++;
        }while (elapsedTime != 0 && !error);
        BOOST_REQUIRE_EQUAL(0, error);
        avgStep = 3600.0 / steps;

        BOOST_REQUIRE_EQUAL(0, swmm_getObjectIndex(SM_NODE, id, &index));
        BOOST_REQUIRE_EQUAL(0, swmm_getNodeStats(index, &nodeStats));
        j1MaxDepth = nodeStats.maxDepth;
        id[0] = 'C';
        for (int i = 0; i < 3; i++)
        {
            id[1] = '1' + i;
            BOOST_REQUIRE_EQUAL(0, swmm_getObjectIndex(SM_LINK, id, &index));
            BOOST_REQUIRE_EQUAL(0, swmm_getLinkStats(index, &linkStats));
            maxFlow = std::max(maxFlow, linkStats.maxFlow);
            // the toolkit reports the count of critical steps divided by 3600
            linkCriticalShare += linkStats.timeCourantCritical * 3600.0 / steps;
        }
        swmm_end();
        BOOST_REQUIRE_EQUAL(0, swmm_getMassBalErr(&runoffErr, &flowErr, &qualErr));
    }
    ~FixtureAfterEnd_SlotChain() {
        swmm_close();
    }
};


BOOST_AUTO_TEST_SUITE(test_dynwave_step)

// Full pipes under SLOT limit the variable step, so the flow iteration converges.
// Fixed steps of 0.1 to 1 s give a -0.08% flow continuity error, a 2.08 m peak
// depth at J1, and a 0.16 m3/s peak pipe flow from the start-up surge.
// Surcharged past 1.78 D, the slot is 0.01 m wide and the pipe area 0.795 m2,
// so c = sqrt(g*a/w) = 27.9 m/s and the step is 0.75 * 10 m / c = 0.267 s,
// above the model's 0.1 s MINIMUM_STEP.
BOOST_FIXTURE_TEST_CASE(slot_full_pipes_limit_step, FixtureAfterEnd_SlotChain){
    BOOST_CHECK_SMALL(flowErr, 0.5f);
    BOOST_CHECK_LT(j1MaxDepth, 2.2);
    BOOST_CHECK_LT(maxFlow, 0.2);
    BOOST_CHECK_GT(linkCriticalShare, 0.9);
    BOOST_CHECK_CLOSE(avgStep, 0.267, 2.0);
}

BOOST_AUTO_TEST_SUITE_END()
