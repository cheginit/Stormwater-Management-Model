/*
 ******************************************************************************
 Project:      OWA SWMM
 Version:      5.2
 Module:       test_quality_balance.cpp
 Description:  tests for the pollutant mass balance
 Authors:      see AUTHORS
 Copyright:    see AUTHORS
 License:      see LICENSE
 ******************************************************************************
*/


#include <boost/test/unit_test.hpp>

#include <fstream>
#include <iterator>
#include <string>

#include "swmm_output.h"
#include "test_solver.hpp"

#define DATA_PATH_INP_POND_DRIES "fx-hydro_pond_dries_quality.inp"
#define DATA_PATH_INP_PONDED_RAIN "fx-hydro_ponded_rain_evaporates.inp"
#define DATA_PATH_INP_RAIN_QUALITY "fx-hydro_rain_quality_runoff.inp"
#define DATA_PATH_INP_PONDED_INFIL "fx-hydro_ponded_infil_evaporates.inp"
#define DATA_PATH_INP_MASS_INFLOW "fx-quality_mass_inflow.inp"


// Returns the first "Continuity Error (%)" value after the table titled `title` in the report.
static double reportedError(const char *title)
{
    std::ifstream rpt(DATA_PATH_RPT);
    std::string line;
    bool inTable = false;

    while (std::getline(rpt, line))
    {
        if (line.find(title) != std::string::npos) inTable = true;
        else if (inTable && line.find("Continuity Error (%)") != std::string::npos)
            return std::stod(line.substr(line.rfind(' ') + 1));
    }
    return 1.0e30;
}

BOOST_AUTO_TEST_SUITE(test_quality_balance)

// A pond that dries by evaporation keeps its pollutant, so the mass left in the
// dried-out unit is booked once and the quality continuity error stays small.
BOOST_AUTO_TEST_CASE(dried_out_mass_is_booked_once){
    int error;
    double elapsedTime = 0.0;
    float runoffErr, flowErr, qualErr;

    BOOST_REQUIRE_EQUAL(0, swmm_open(DATA_PATH_INP_POND_DRIES, DATA_PATH_RPT, DATA_PATH_OUT));
    BOOST_REQUIRE_EQUAL(0, swmm_start(0));
    do
    {
        error = swmm_step(&elapsedTime);
    }while (elapsedTime != 0 && !error);
    BOOST_REQUIRE_EQUAL(0, error);
    swmm_end();
    BOOST_REQUIRE_EQUAL(0, swmm_getMassBalErr(&runoffErr, &flowErr, &qualErr));
    BOOST_CHECK_SMALL(qualErr, 2.0f);
    swmm_close();
}

// Rain-borne pollutant held in ponded water that evaporates stays on the
// surface, so the runoff quality continuity error stays small.
BOOST_AUTO_TEST_CASE(evaporating_pond_keeps_its_pollutant){
    int error;
    double elapsedTime = 0.0;

    BOOST_REQUIRE_EQUAL(0, swmm_open(DATA_PATH_INP_PONDED_RAIN, DATA_PATH_RPT, DATA_PATH_OUT));
    BOOST_REQUIRE_EQUAL(0, swmm_start(0));
    do
    {
        error = swmm_step(&elapsedTime);
    }while (elapsedTime != 0 && !error);
    BOOST_REQUIRE_EQUAL(0, error);
    swmm_end();
    swmm_close();
    BOOST_CHECK_SMALL(reportedError("Runoff Quality Continuity"), 1.0);
}

// Infiltration and evaporation draw the same ponded water down; the pollutant
// leaves with the infiltrated water, so none is created.
BOOST_AUTO_TEST_CASE(infiltrating_pond_creates_no_pollutant){
    int error;
    double elapsedTime = 0.0;

    BOOST_REQUIRE_EQUAL(0, swmm_open(DATA_PATH_INP_PONDED_INFIL, DATA_PATH_RPT, DATA_PATH_OUT));
    BOOST_REQUIRE_EQUAL(0, swmm_start(0));
    do
    {
        error = swmm_step(&elapsedTime);
    }while (elapsedTime != 0 && !error);
    BOOST_REQUIRE_EQUAL(0, error);
    swmm_end();
    swmm_close();
    BOOST_CHECK_SMALL(reportedError("Runoff Quality Continuity"), 1.0);
}

// Evaporation concentrates the pollutant left in ponded water. Nothing
// infiltrates or runs off, so the pond holds all the 10 mg/L rain in the
// water that has not evaporated: concentration = 10 * precip / (precip - evap).
BOOST_AUTO_TEST_CASE(evaporating_pond_concentration_follows_its_volume){
    int error, index, n;
    double elapsedTime = 0.0, conc = 0.0, expected = 0.0, area, vRain;
    double *c = NULL;
    SM_SubcatchStats stats;

    BOOST_REQUIRE_EQUAL(0, swmm_open(DATA_PATH_INP_PONDED_RAIN, DATA_PATH_RPT, DATA_PATH_OUT));
    BOOST_REQUIRE_EQUAL(0, swmm_start(0));
    BOOST_REQUIRE_EQUAL(0, swmm_getObjectIndex(SM_SUBCATCH, (char *)"S1", &index));
    do
    {
        error = swmm_step(&elapsedTime);
        if (conc == 0.0 && elapsedTime >= 4.0 / 24.0)
        {
            BOOST_REQUIRE_EQUAL(0, swmm_getSubcatchPollut(index, SM_CPONDED, &c, &n));
            conc = c[0];
            swmm_freeMemory(c);
            // stats give rain as a depth (in) and evaporation as a volume (ft3)
            BOOST_REQUIRE_EQUAL(0, swmm_getSubcatchStats(index, &stats));
            BOOST_REQUIRE_EQUAL(0, swmm_getSubcatchParam(index, SM_AREA, &area));
            vRain = stats.precip / 12.0 * area * 43560.0;
            expected = 10.0 * vRain / (vRain - stats.evap);
        }
    }while (elapsedTime != 0 && !error);
    BOOST_REQUIRE_EQUAL(0, error);
    swmm_end();
    swmm_close();
    BOOST_CHECK_GT(expected, 15.0);
    BOOST_CHECK_CLOSE(conc, expected, 1.0);
}

// With no losses and rain as the only pollutant source, runoff carries the
// rain's concentration (10 mg/L) at every reported period.
BOOST_AUTO_TEST_CASE(runoff_keeps_rain_concentration){
    int error, nPeriods, dimRunoff, dimConc;
    double elapsedTime = 0.0;
    float *runoff = NULL, *conc = NULL;
    SMO_Handle handle = NULL;

    BOOST_REQUIRE_EQUAL(0, swmm_open(DATA_PATH_INP_RAIN_QUALITY, DATA_PATH_RPT, DATA_PATH_OUT));
    BOOST_REQUIRE_EQUAL(0, swmm_start(1));
    do
    {
        error = swmm_step(&elapsedTime);
    }while (elapsedTime != 0 && !error);
    BOOST_REQUIRE_EQUAL(0, error);
    swmm_end();
    swmm_close();

    BOOST_REQUIRE_EQUAL(0, SMO_init(&handle));
    BOOST_REQUIRE_EQUAL(0, SMO_open(handle, DATA_PATH_OUT));
    BOOST_REQUIRE_EQUAL(0, SMO_getTimes(handle, SMO_numPeriods, &nPeriods));
    BOOST_REQUIRE_EQUAL(0, SMO_getSubcatchSeries(handle, 0, SMO_runoff_rate, 0, nPeriods - 1, &runoff, &dimRunoff));
    BOOST_REQUIRE_EQUAL(0, SMO_getSubcatchSeries(handle, 0, SMO_pollutant_conc_subcatch, 0, nPeriods - 1, &conc, &dimConc));
    BOOST_REQUIRE_EQUAL(dimRunoff, dimConc);
    for (int i = 0; i < dimConc; i++)
    {
        if (runoff[i] > 0.0f) BOOST_CHECK_CLOSE(conc[i], 10.0f, 0.1f);
    }
    SMO_freeMemory(runoff);
    SMO_freeMemory(conc);
    SMO_close(handle);
}

// J1 holds 2000 ft3 of water and takes 28.317 mg/s of TSS but no water for its
// first 2 h, so the mass mixes into the standing water: 1.5 h in it holds
// 28.317 * 5400 mg in 2000 * 28.317 L, or 2.7 mg/L.
BOOST_AUTO_TEST_CASE(mass_inflow_mixes_into_standing_water){
    int error, index, length;
    double elapsedTime = 0.0;
    double *qual = NULL;
    double conc = -1.0;
    float runoffErr, flowErr, qualErr;

    BOOST_REQUIRE_EQUAL(0, swmm_open("fx-quality_mass_into_standing_water.inp", DATA_PATH_RPT, DATA_PATH_OUT));
    BOOST_REQUIRE_EQUAL(0, swmm_start(0));
    BOOST_REQUIRE_EQUAL(0, swmm_getObjectIndex(SM_NODE, const_cast<char *>("J1"), &index));
    do
    {
        error = swmm_step(&elapsedTime);
        // elapsedTime is in days
        if (conc < 0.0 && elapsedTime >= 1.5 / 24.0 && !error)
        {
            BOOST_REQUIRE_EQUAL(0, swmm_getNodePollut(index, SM_NODEQUAL, &qual, &length));
            conc = qual[0];
            swmm_freeMemory(qual);
        }
    }while (elapsedTime != 0 && !error);
    BOOST_REQUIRE_EQUAL(0, error);
    swmm_end();
    BOOST_REQUIRE_EQUAL(0, swmm_getMassBalErr(&runoffErr, &flowErr, &qualErr));
    swmm_close();
    BOOST_CHECK_CLOSE(conc, 2.7, 1.0);
    BOOST_CHECK_SMALL(qualErr, 1.0f);
}

// Runs `inp` to its end and returns its quality continuity error, with the
// TSS load outfall O1 discharged (lbs) in `load`.
static float runOutfallLoad(const char *inp, double *load)
{
    int error, o1;
    double elapsedTime = 0.0;
    float runoffErr, flowErr, qualErr;
    SM_OutfallStats stats = {0};

    stats.totalLoad = load;
    BOOST_REQUIRE_EQUAL(0, swmm_open(inp, DATA_PATH_RPT, DATA_PATH_OUT));
    BOOST_REQUIRE_EQUAL(0, swmm_start(0));
    BOOST_REQUIRE_EQUAL(0, swmm_getObjectIndex(SM_NODE, const_cast<char *>("O1"), &o1));
    do
    {
        error = swmm_step(&elapsedTime);
    }while (elapsedTime != 0 && !error);
    BOOST_REQUIRE_EQUAL(0, error);
    BOOST_REQUIRE_EQUAL(0, swmm_getOutfallStats(o1, &stats));
    swmm_end();
    BOOST_REQUIRE_EQUAL(0, swmm_getMassBalErr(&runoffErr, &flowErr, &qualErr));
    swmm_close();
    return qualErr;
}

// J1 takes 28.317 mg/s of TSS but no water for its first 2 h. That mass has
// nothing to carry it, so it is not counted as inflow, and the report says so.
BOOST_AUTO_TEST_CASE(mass_inflow_at_dry_junction_is_not_counted){
    double load[1];
    float qualErr = runOutfallLoad("fx-quality_mass_inflow_dry_junction.inp", load);

    BOOST_CHECK_SMALL(qualErr, 1.0f);
    std::ifstream rpt(DATA_PATH_RPT);
    std::string text((std::istreambuf_iterator<char>(rpt)), std::istreambuf_iterator<char>());
    BOOST_CHECK(text.find("WARNING 13: pollutant mass inflow not counted while no water flows to Node J1")
                != std::string::npos);
}

// O1 holds 1 h of a 28.317 mg/s MASS inflow while no water reaches it, and a
// hot start file carries that mass into a second run. There O1 discharges it
// with the next hour's load: 2 * 28.317 * 3600 mg, or 0.4495 lb.
BOOST_AUTO_TEST_CASE(outfall_held_mass_carries_through_hot_start){
    double load[1];
    float qualErr = runOutfallLoad("fx-quality_outfall_held_mass_save.inp", load);

    BOOST_CHECK_SMALL(load[0], 1.0e-6);
    BOOST_CHECK_SMALL(qualErr, 1.0f);
    qualErr = runOutfallLoad("fx-quality_outfall_held_mass_use.inp", load);
    BOOST_CHECK_CLOSE(load[0], 2.0 * 28.317 * 3600.0 / 453592.37, 1.0);
    BOOST_CHECK_SMALL(qualErr, 1.0f);
}

// A MASS inflow of 28.317 mg/s into a steady 1 cfs flow mixes to 1 mg/L, since
// a cubic foot holds 28.317 L; the load is converted to internal units once.
BOOST_AUTO_TEST_CASE(mass_inflow_is_converted_once){
    int error, index, length;
    double elapsedTime = 0.0;
    double *qual = NULL;
    double conc = 0.0;

    BOOST_REQUIRE_EQUAL(0, swmm_open(DATA_PATH_INP_MASS_INFLOW, DATA_PATH_RPT, DATA_PATH_OUT));
    BOOST_REQUIRE_EQUAL(0, swmm_start(0));
    BOOST_REQUIRE_EQUAL(0, swmm_getObjectIndex(SM_NODE, const_cast<char *>("J1"), &index));
    do
    {
        error = swmm_step(&elapsedTime);
        if (elapsedTime != 0 && !error)
        {
            BOOST_REQUIRE_EQUAL(0, swmm_getNodePollut(index, SM_NODEQUAL, &qual, &length));
            conc = qual[0];
            swmm_freeMemory(qual);
        }
    }while (elapsedTime != 0 && !error);
    BOOST_REQUIRE_EQUAL(0, error);
    swmm_end();
    swmm_close();
    BOOST_CHECK_CLOSE(conc, 1.0, 0.01);
}

// Runs `inp` and returns its quality continuity error, with the final TSS
// concentration at each of the `n` nodes named in `nodes` in `conc`.
static float runNodeConcen(const char *inp, const char *nodes[], double conc[], int n)
{
    int error, length, index[2];
    double elapsedTime = 0.0;
    double *qual = NULL;
    float runoffErr, flowErr, qualErr;

    BOOST_REQUIRE_EQUAL(0, swmm_open(inp, DATA_PATH_RPT, DATA_PATH_OUT));
    BOOST_REQUIRE_EQUAL(0, swmm_start(0));
    for (int i = 0; i < n; i++)
        BOOST_REQUIRE_EQUAL(0, swmm_getObjectIndex(SM_NODE, const_cast<char *>(nodes[i]), &index[i]));
    do
    {
        error = swmm_step(&elapsedTime);
        for (int i = 0; elapsedTime != 0 && !error && i < n; i++)
        {
            BOOST_REQUIRE_EQUAL(0, swmm_getNodePollut(index[i], SM_NODEQUAL, &qual, &length));
            conc[i] = qual[0];
            swmm_freeMemory(qual);
        }
    }while (elapsedTime != 0 && !error);
    BOOST_REQUIRE_EQUAL(0, error);
    swmm_end();
    BOOST_REQUIRE_EQUAL(0, swmm_getMassBalErr(&runoffErr, &flowErr, &qualErr));
    swmm_close();
    return qualErr;
}

// Under kinematic wave J2 loses 1 cfs of the 2 cfs at 100 mg/L that C1
// delivers, so the water at J2 and the water withdrawn stay at 100 mg/L.
BOOST_AUTO_TEST_CASE(kinwave_lateral_withdrawal_keeps_concentration){
    const char *nodes[] = {"J2"};
    double conc[1];
    float qualErr = runNodeConcen("fx-quality_kinwave_lateral_withdrawal.inp", nodes, conc, 1);

    BOOST_CHECK_CLOSE(conc[0], 100.0, 0.5);
    BOOST_CHECK_SMALL(qualErr, 1.0f);
}

// Bypass node J2 takes 3 cfs of inflow besides the street flow that grate G1
// partly captures to K1; every inflow carries 100 mg/L, so J2 and K1 do too.
BOOST_AUTO_TEST_CASE(inlet_bypass_node_inflow_keeps_concentration){
    const char *nodes[] = {"J2", "K1"};
    double conc[2];
    float qualErr = runNodeConcen("fx-quality_inlet_bypass_inflow.inp", nodes, conc, 2);

    BOOST_CHECK_CLOSE(conc[0], 100.0, 0.5);
    BOOST_CHECK_CLOSE(conc[1], 100.0, 0.5);
    BOOST_CHECK_SMALL(qualErr, 1.0f);
}

// J2 takes 2 cfs of dry weather flow and loses 1 cfs to a negative inflow,
// which leaves at J2's 100 mg/L.
BOOST_AUTO_TEST_CASE(lateral_withdrawal_leaves_at_node_concentration){
    const char *nodes[] = {"J2"};
    double conc[1];
    float qualErr = runNodeConcen("fx-quality_mixed_lateral_flows.inp", nodes, conc, 1);

    BOOST_CHECK_CLOSE(conc[0], 100.0, 0.5);
    BOOST_CHECK_SMALL(qualErr, 1.0f);
}

BOOST_AUTO_TEST_SUITE_END()
