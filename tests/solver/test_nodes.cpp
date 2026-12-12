#include <cmath>
#include <boost/test/unit_test.hpp>

#include "test_solver.hpp"

#define DATA_PATH_INP_WEIR_CFS "fx-nodes_weir_divider_cfs.inp"
#define DATA_PATH_INP_WEIR_MGD "fx-nodes_weir_divider_mgd.inp"


// Runs a divider model to its end and returns the share of the divider's
// inflow that the diversion link C2 carries.
static double divertedFraction(const char *inp)
{
    int error, c1, c2;
    double elapsedTime = 0.0, q1, q2;

    BOOST_REQUIRE_EQUAL(0, swmm_open(inp, DATA_PATH_RPT, DATA_PATH_OUT));
    BOOST_REQUIRE_EQUAL(0, swmm_start(0));
    do
    {
        error = swmm_step(&elapsedTime);
    }while (elapsedTime != 0 && !error);
    BOOST_REQUIRE_EQUAL(0, error);
    swmm_getObjectIndex(SM_LINK, "C1", &c1);
    swmm_getObjectIndex(SM_LINK, "C2", &c2);
    swmm_getLinkResult(c1, SM_LINKFLOW, &q1);
    swmm_getLinkResult(c2, SM_LINKFLOW, &q2);
    swmm_end();
    swmm_close();
    return q2 / (q1 + q2);
}


BOOST_AUTO_TEST_SUITE(test_nodes)

// A weir divider whose minimum flow equals its full-weir flow (10 cfs) has no
// flow range to divide over.
BOOST_AUTO_TEST_CASE(weir_divider_rejects_equal_min_and_full_flow){
    BOOST_CHECK_EQUAL(137, swmm_open("fx-nodes_weir_divider_equal_flows.inp", DATA_PATH_RPT, DATA_PATH_OUT));
    swmm_close();
}

// Dynamic wave can route a divider through a DUMMY outlet link, so its weir
// flows are checked too (minimum flow 8 MGD is above the 10 cfs full-weir flow).
BOOST_AUTO_TEST_CASE(dynwave_checks_weir_divider_flows){
    BOOST_CHECK_EQUAL(137, swmm_open("fx-nodes_weir_divider_dynwave.inp", DATA_PATH_RPT, DATA_PATH_OUT));
    swmm_close();
}

// 1346.493 GPM is the 3 cfs full-weir flow; its conversion lands just below it.
BOOST_AUTO_TEST_CASE(weir_divider_rejects_min_flow_equal_in_other_units){
    BOOST_CHECK_EQUAL(137, swmm_open("fx-nodes_weir_divider_gpm_equal_flows.inp", DATA_PATH_RPT, DATA_PATH_OUT));
    swmm_close();
}

// A weir divider diverts the same share of its inflow in any flow units. The
// 5 cfs inflow is half of the 10 cfs full-weir flow, so the share is
// 0.5^1.5 / 0.5 = 0.7071.
BOOST_AUTO_TEST_CASE(weir_divider_is_flow_unit_independent){
    double cfs = divertedFraction(DATA_PATH_INP_WEIR_CFS);
    double mgd = divertedFraction(DATA_PATH_INP_WEIR_MGD);

    BOOST_CHECK_CLOSE(cfs, std::pow(0.5, 0.5), 0.1);
    BOOST_CHECK_CLOSE(mgd, cfs, 0.1);
}

BOOST_AUTO_TEST_SUITE_END()
