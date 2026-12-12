/*
 ******************************************************************************
 Project:      OWA SWMM
 Version:      5.2
 Module:       test_system_runoff.cpp
 Description:  tests for system-wide runoff results
 Authors:      see AUTHORS
 Copyright:    see AUTHORS
 License:      see LICENSE
 ******************************************************************************
*/


#include <boost/test/unit_test.hpp>

#include "swmm_output.h"
#include "test_solver.hpp"

#define DATA_PATH_INP_CHAIN "fx-hydro_subcatch_chain.inp"
#define DATA_PATH_INP_CHAIN_LID "fx-hydro_subcatch_chain_lid_drain.inp"


// Sums a series of values over all reporting periods.
static double total(const float *series, int n)
{
    double sum = 0.0;
    for (int i = 0; i < n; i++) sum += series[i];
    return sum;
}

// Runs a model to its end, saving results to the output file.
static void runModel(const char *inp)
{
    int error;
    double elapsedTime = 0.0;

    BOOST_REQUIRE_EQUAL(0, swmm_open(inp, DATA_PATH_RPT, DATA_PATH_OUT));
    BOOST_REQUIRE_EQUAL(0, swmm_start(1));
    do
    {
        error = swmm_step(&elapsedTime);
    }while (elapsedTime != 0 && !error);
    BOOST_REQUIRE_EQUAL(0, error);
    swmm_end();
    swmm_close();
}


BOOST_AUTO_TEST_SUITE(test_system_runoff)

// Runoff that one subcatchment sends to another is counted once in the system
// runoff, which with no losses matches the inflow reaching the outfall.
BOOST_AUTO_TEST_CASE(chained_subcatchments_count_once){
    int nPeriods, dimSys, dimNode;
    float *sysRunoff = NULL, *outfallInflow = NULL;
    SMO_Handle handle = NULL;

    runModel(DATA_PATH_INP_CHAIN);

    BOOST_REQUIRE_EQUAL(0, SMO_init(&handle));
    BOOST_REQUIRE_EQUAL(0, SMO_open(handle, DATA_PATH_OUT));
    BOOST_REQUIRE_EQUAL(0, SMO_getTimes(handle, SMO_numPeriods, &nPeriods));
    BOOST_REQUIRE_EQUAL(0, SMO_getSystemSeries(handle, SMO_runoff_flow, 0, nPeriods - 1, &sysRunoff, &dimSys));
    BOOST_REQUIRE_EQUAL(0, SMO_getNodeSeries(handle, 1, SMO_total_inflow, 0, nPeriods - 1, &outfallInflow, &dimNode));
    BOOST_REQUIRE_EQUAL(dimSys, dimNode);
    BOOST_CHECK_CLOSE(total(sysRunoff, dimSys), total(outfallInflow, dimNode), 2.0);
    SMO_freeMemory(sysRunoff);
    SMO_freeMemory(outfallInflow);
    SMO_close(handle);
}

// An LID underdrain that bypasses the downstream subcatchment and goes to a
// node is counted in the system runoff, which equals the nodes' lateral inflow.
BOOST_AUTO_TEST_CASE(lid_drain_to_node_counts_once){
    int nPeriods, dimSys, dimNode, dimSize, *size = NULL;
    float *sysRunoff = NULL, *latFlow = NULL;
    double latTotal = 0.0;
    SMO_Handle handle = NULL;

    runModel(DATA_PATH_INP_CHAIN_LID);

    BOOST_REQUIRE_EQUAL(0, SMO_init(&handle));
    BOOST_REQUIRE_EQUAL(0, SMO_open(handle, DATA_PATH_OUT));
    BOOST_REQUIRE_EQUAL(0, SMO_getTimes(handle, SMO_numPeriods, &nPeriods));
    BOOST_REQUIRE_EQUAL(0, SMO_getProjectSize(handle, &size, &dimSize));
    BOOST_REQUIRE_EQUAL(0, SMO_getSystemSeries(handle, SMO_runoff_flow, 0, nPeriods - 1, &sysRunoff, &dimSys));
    for (int k = 0; k < size[SMO_node]; k++)
    {
        BOOST_REQUIRE_EQUAL(0, SMO_getNodeSeries(handle, k, SMO_lateral_inflow, 0, nPeriods - 1, &latFlow, &dimNode));
        BOOST_REQUIRE_EQUAL(dimSys, dimNode);
        latTotal += total(latFlow, dimNode);
        SMO_freeMemory(latFlow);
    }
    BOOST_CHECK_CLOSE(total(sysRunoff, dimSys), latTotal, 1.0);
    SMO_freeMemory(sysRunoff);
    SMO_freeMemory(size);
    SMO_close(handle);
}

BOOST_AUTO_TEST_SUITE_END()
