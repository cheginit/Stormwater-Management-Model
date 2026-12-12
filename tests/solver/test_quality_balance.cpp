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

BOOST_AUTO_TEST_SUITE_END()
