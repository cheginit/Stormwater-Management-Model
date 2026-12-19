#include <cmath>
#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>
#include <boost/test/unit_test.hpp>

#include "test_solver.hpp"

#define DATA_PATH_INP_WEIR_CFS "fx-nodes_weir_divider_cfs.inp"
#define DATA_PATH_INP_WEIR_MGD "fx-nodes_weir_divider_mgd.inp"
#define DATA_PATH_INP_TIDAL "fx-nodes_tidal_start_time.inp"
#define DATA_PATH_INP_TIDAL_HOUR "fx-nodes_tidal_hour_of_day.inp"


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

// Runs a model to its end and returns the head at outfall O1.
static double finalOutfallHead(const char *inp)
{
    int error, index;
    double elapsedTime = 0.0, head = 0.0;

    BOOST_REQUIRE_EQUAL(0, swmm_open(inp, DATA_PATH_RPT, DATA_PATH_OUT));
    BOOST_REQUIRE_EQUAL(0, swmm_start(0));
    swmm_getObjectIndex(SM_NODE, "O1", &index);
    do
    {
        error = swmm_step(&elapsedTime);
        // the call that returns elapsedTime 0 still computes the final step
        swmm_getNodeResult(index, SM_NODEHEAD, &head);
    }while (elapsedTime != 0 && !error);
    BOOST_REQUIRE_EQUAL(0, error);
    swmm_end();
    swmm_close();
    return head;
}

// Runs a model to its end and returns its quality continuity error, with link
// C1's flow and first n pollutant concentrations 2 h into the run.
static float runBackflow(const char *inp, double *q, double *c, int n)
{
    int c1, length;
    double elapsedTime = 0.0;
    double *qual = NULL;
    float runoffErr, flowErr, qualErr;

    *q = 0.0;
    BOOST_REQUIRE_EQUAL(0, swmm_open(inp, DATA_PATH_RPT, DATA_PATH_OUT));
    BOOST_REQUIRE_EQUAL(0, swmm_start(0));
    BOOST_REQUIRE_EQUAL(0, swmm_getObjectIndex(SM_LINK, const_cast<char *>("C1"), &c1));
    do
    {
        BOOST_REQUIRE_EQUAL(0, swmm_step(&elapsedTime));
        // elapsedTime is in days
        if (*q == 0.0 && elapsedTime >= 2.0 / 24.0)
        {
            BOOST_REQUIRE_EQUAL(0, swmm_getLinkResult(c1, SM_LINKFLOW, q));
            BOOST_REQUIRE_EQUAL(0, swmm_getLinkPollut(c1, SM_LINKQUAL, &qual, &length));
            BOOST_REQUIRE_GE(length, n);
            for (int p = 0; p < n; p++) c[p] = qual[p];
            swmm_freeMemory(qual);
        }
    }while (elapsedTime != 0);
    swmm_end();
    BOOST_REQUIRE_EQUAL(0, swmm_getMassBalErr(&runoffErr, &flowErr, &qualErr));
    swmm_close();
    return qualErr;
}

BOOST_AUTO_TEST_SUITE(test_nodes)

// Fixed-stage outfall O1 only feeds flow into the system through C1, so it
// discharges nothing and receives no inflow, and the routing interface file
// shows C1's flow as O1's negative discharge; all of that flow leaves through O2.
BOOST_AUTO_TEST_CASE(outfall_reverse_flow_is_not_discharge){
    int o1, o2, c1;
    double elapsedTime = 0.0, vO1, vO2, qC1;
    SM_OutfallStats o1Stats = {0.0, 0.0, NULL, 0};
    SM_RoutingTotals totals;

    BOOST_REQUIRE_EQUAL(0, swmm_open("fx-nodes_outfall_reverse_flow.inp", DATA_PATH_RPT, DATA_PATH_OUT));
    BOOST_REQUIRE_EQUAL(0, swmm_start(1));
    BOOST_REQUIRE_EQUAL(0, swmm_getObjectIndex(SM_NODE, const_cast<char *>("O1"), &o1));
    BOOST_REQUIRE_EQUAL(0, swmm_getObjectIndex(SM_NODE, const_cast<char *>("O2"), &o2));
    BOOST_REQUIRE_EQUAL(0, swmm_getObjectIndex(SM_LINK, const_cast<char *>("C1"), &c1));
    do
    {
        BOOST_REQUIRE_EQUAL(0, swmm_step(&elapsedTime));
    }while (elapsedTime != 0);
    BOOST_REQUIRE_EQUAL(0, swmm_getLinkResult(c1, SM_LINKFLOW, &qC1));
    BOOST_REQUIRE_EQUAL(0, swmm_getOutfallStats(o1, &o1Stats));
    BOOST_REQUIRE_EQUAL(0, swmm_getNodeTotalInflow(o1, &vO1));
    BOOST_REQUIRE_EQUAL(0, swmm_getNodeTotalInflow(o2, &vO2));
    BOOST_REQUIRE_EQUAL(0, swmm_getSystemRoutingTotals(&totals));
    swmm_end();
    swmm_close();

    BOOST_REQUIRE_GT(totals.exInflow, 0.0);
    BOOST_REQUIRE_LT(qC1, 0.0);
    BOOST_CHECK_EQUAL(o1Stats.totalPeriods, 0);
    BOOST_CHECK_EQUAL(vO1, 0.0);
    BOOST_CHECK_CLOSE(vO2, totals.exInflow, 1.0);

    // interface file rows read: node, year, month, day, hour, minute, second, flow
    int rows = 0;
    std::string line, id;
    std::ifstream ifc("fx-nodes_outfall_reverse_flow.ifc");
    while (std::getline(ifc, line))
    {
        int yr, mon, day, hr, min, sec;
        double q;
        std::istringstream row(line);
        if (row >> id >> yr >> mon >> day >> hr >> min >> sec >> q && id == "O1")
        {
            // the row at the start time holds the initial, dry state
            if (hr == 0 && min == 0) continue;
            rows++;
            BOOST_CHECK_CLOSE(q, qC1, 1.0);
        }
    }
    ifc.close();
    std::remove("fx-nodes_outfall_reverse_flow.ifc");
    BOOST_CHECK_GT(rows, 0);
}

// A weir divider whose minimum flow equals its full-weir flow (10 cfs) has no
// flow range to divide over.
// Under kinematic wave O1 withdraws 2 cfs from 3 h on, more than the 1 cfs C1
// delivers, so it discharges 1 cfs at 100 mg/L TSS for 3 h and nothing after.
BOOST_AUTO_TEST_CASE(kinwave_outfall_withdrawal_is_not_negative_discharge){
    int o1;
    double elapsedTime = 0.0, volume;
    SM_OutfallStats stats = {0};
    double load[1];

    stats.totalLoad = load;
    BOOST_REQUIRE_EQUAL(0, swmm_open("fx-nodes_kinwave_outfall_withdrawal.inp", DATA_PATH_RPT, DATA_PATH_OUT));
    BOOST_REQUIRE_EQUAL(0, swmm_start(0));
    do
    {
        BOOST_REQUIRE_EQUAL(0, swmm_step(&elapsedTime));
    }while (elapsedTime != 0);
    swmm_getObjectIndex(SM_NODE, "O1", &o1);
    BOOST_REQUIRE_EQUAL(0, swmm_getNodeTotalInflow(o1, &volume));
    BOOST_REQUIRE_EQUAL(0, swmm_getOutfallStats(o1, &stats));
    swmm_end();
    swmm_close();

    // 3 h at 1 cfs is 10800 ft3, carrying 10800 * 28.317 L * 100 mg/L in lbs
    BOOST_CHECK_CLOSE(volume, 10800.0, 1.0);
    BOOST_CHECK_CLOSE(load[0], 10800.0 * 28.317 * 100.0 / 453592.37, 1.0);
}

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

// A tidal outfall reads its curve at the clock time, so a run that starts at 06:00
// is at the 12:00 stage of the curve when it reaches 12:00.
BOOST_AUTO_TEST_CASE(tidal_outfall_uses_clock_time){
    BOOST_CHECK_CLOSE(finalOutfallHead(DATA_PATH_INP_TIDAL), 12.0, 0.01);
}

// The tidal curve's abscissa is the hour of the day, so a curve that starts at
// hour 6 gives the 12:00 stage at 12:00.
BOOST_AUTO_TEST_CASE(tidal_curve_abscissa_is_hour_of_day){
    BOOST_CHECK_CLOSE(finalOutfallHead(DATA_PATH_INP_TIDAL_HOUR), 12.0, 0.01);
}

// Flow enters only through fixed-stage outfall O1 and steady-state steps may
// be skipped: every step's reverse inflow must reach the mass balance.
BOOST_AUTO_TEST_CASE(skip_steady_state_keeps_outfall_reverse_inflow){
    double elapsedTime = 0.0;
    float runoffErr, flowErr, qualErr;

    BOOST_REQUIRE_EQUAL(0, swmm_open("fx-nodes_outfall_reverse_flow_skip.inp", DATA_PATH_RPT, DATA_PATH_OUT));
    BOOST_REQUIRE_EQUAL(0, swmm_start(0));
    do
    {
        BOOST_REQUIRE_EQUAL(0, swmm_step(&elapsedTime));
    }while (elapsedTime != 0);
    swmm_end();
    BOOST_REQUIRE_EQUAL(0, swmm_getMassBalErr(&runoffErr, &flowErr, &qualErr));
    swmm_close();
    BOOST_CHECK_SMALL(flowErr, 1.0f);
}

// O1's stage rises above J1 from 1 h to 3 h, so C1 carries water drawn back in
// through O1. TSS takes O1's CONCEN inflow (500 mg/L); NH3, with none at O1,
// keeps the 100 mg/L that O1 last discharged. The mass that enters is booked.
BOOST_AUTO_TEST_CASE(outfall_backflow_carries_concen_inflow){
    double q, c[2];
    float qualErr = runBackflow("fx-nodes_outfall_backflow_quality.inp", &q, c, 2);

    BOOST_REQUIRE_LT(q, 0.0);
    BOOST_CHECK_CLOSE(c[0], 500.0, 0.1);
    BOOST_CHECK_CLOSE(c[1], 100.0, 0.1);
    BOOST_CHECK_SMALL(qualErr, 1.0f);
}

// O1 also takes 1 cfs of dry weather flow at 100 mg/L TSS, so C1 carries that
// flow mixed with the rest, drawn back in from O1's boundary at 500 mg/L.
BOOST_AUTO_TEST_CASE(outfall_backflow_mixes_with_outfall_inflow){
    double q, c[1];
    float qualErr = runBackflow("fx-nodes_outfall_backflow_lateral.inp", &q, c, 1);

    BOOST_REQUIRE_LT(q, -1.0);
    BOOST_CHECK_CLOSE(c[0], (100.0 + (-q - 1.0) * 500.0) / -q, 0.5);
    BOOST_CHECK_SMALL(qualErr, 1.0f);
}

// O1's 1 cfs of dry weather flow is treated to 50 mg/L TSS before it mixes
// with the water drawn back in from O1's boundary at 500 mg/L, which is not treated.
BOOST_AUTO_TEST_CASE(outfall_backflow_mixes_with_treated_inflow){
    double q, c[1];
    float qualErr = runBackflow("fx-nodes_outfall_backflow_treated.inp", &q, c, 1);

    BOOST_REQUIRE_LT(q, -1.0);
    BOOST_CHECK_CLOSE(c[0], (50.0 + (-q - 1.0) * 500.0) / -q, 0.5);
    BOOST_CHECK_SMALL(qualErr, 1.0f);
}

// Under kinematic wave O1 withdraws more than C1 delivers from 1 h on and takes
// the rest from its boundary at 500 mg/L; most steps are skipped as steady, and
// each one still books the mass that enters through O1.
BOOST_AUTO_TEST_CASE(kinwave_skipped_steps_book_outfall_backflow_mass){
    double q, c[1];
    float qualErr = runBackflow("fx-nodes_kinwave_outfall_withdrawal_skip.inp", &q, c, 1);

    BOOST_CHECK_SMALL(qualErr, 1.0f);
}

// O1 takes a MASS inflow of TSS. While it draws water back in with no inflow
// of its own, that mass waits for O1's next discharge, so it is still booked once.
BOOST_AUTO_TEST_CASE(outfall_holds_mass_inflow_while_drawing_flow_back_in){
    double q, c[1];
    float qualErr = runBackflow("fx-nodes_outfall_backflow_mass.inp", &q, c, 1);

    BOOST_REQUIRE_LT(q, 0.0);
    BOOST_CHECK_SMALL(qualErr, 1.0f);
}

BOOST_AUTO_TEST_SUITE_END()
