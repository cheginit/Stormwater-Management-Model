/*
 ******************************************************************************
 Project:      OWA SWMM
 Version:      5.2
 Module:       test_exfil.cpp
 Description:  tests for storage unit exfiltration
 Authors:      see AUTHORS
 Copyright:    see AUTHORS
 License:      see LICENSE
 ******************************************************************************
*/


#include <boost/test/unit_test.hpp>

#include "test_solver.hpp"

#define DATA_PATH_INP_EXFIL_SI "storage_exfil_si.inp"
#define DATA_PATH_INP_EXFIL_PEAKED "fx-storage_exfil_peaked_curve.inp"


struct FixtureBeforeEnd_ExfilSI{
    FixtureBeforeEnd_ExfilSI() {
        swmm_open(DATA_PATH_INP_EXFIL_SI, DATA_PATH_RPT, DATA_PATH_OUT);
        swmm_start(0);

        int error;
        double elapsedTime = 0.0;
        do
        {
            error = swmm_step(&elapsedTime);
        }while (elapsedTime != 0 && !error);
        BOOST_REQUIRE_EQUAL(0, error);
    }
    ~FixtureBeforeEnd_ExfilSI() {
        swmm_end();
        swmm_close();
    }
};

struct FixtureBeforeEnd_ExfilPeaked{
    FixtureBeforeEnd_ExfilPeaked() {
        swmm_open(DATA_PATH_INP_EXFIL_PEAKED, DATA_PATH_RPT, DATA_PATH_OUT);
        swmm_start(0);

        int error;
        double elapsedTime = 0.0;
        do
        {
            error = swmm_step(&elapsedTime);
        }while (elapsedTime != 0 && !error);
        BOOST_REQUIRE_EQUAL(0, error);
    }
    ~FixtureBeforeEnd_ExfilPeaked() {
        swmm_end();
        swmm_close();
    }
};


double exfilLoss(const char *id)
{
    int index;
    SM_StorageStats stats;

    BOOST_REQUIRE_EQUAL(0, swmm_getObjectIndex(SM_NODE, const_cast<char *>(id), &index));
    BOOST_REQUIRE_EQUAL(0, swmm_getStorageStats(index, &stats));
    return stats.exfilLosses;
}


BOOST_AUTO_TEST_SUITE(test_storage_exfil)

// An analytical shape must seep like a TABULAR curve of the same area, whose
// bottom and bank areas are converted from SI units.
BOOST_FIXTURE_TEST_CASE(si_shapes_match_tabular, FixtureBeforeEnd_ExfilSI){
    double tabular = exfilLoss("FUN_T");
    BOOST_REQUIRE_GT(tabular, 0.0);
    BOOST_CHECK_CLOSE(exfilLoss("FUN"), tabular, 0.01);
    BOOST_CHECK_CLOSE(exfilLoss("PYR"), tabular, 0.01);

    double circle = exfilLoss("CIRC_T");
    BOOST_CHECK_CLOSE(exfilLoss("CYL"), circle, 0.01);
    BOOST_CHECK_CLOSE(exfilLoss("CON"), circle, 0.01);

    BOOST_CHECK_CLOSE(exfilLoss("PAR"), exfilLoss("PAR_T"), 0.01);
}

// Above its peak depth a curve keeps its peak bank area, so a unit sitting
// past a 200 ft2 peak seeps like a flat 200 ft2 unit.
BOOST_FIXTURE_TEST_CASE(bank_area_holds_past_curve_peak, FixtureBeforeEnd_ExfilPeaked){
    double flat = exfilLoss("FLAT");
    BOOST_REQUIRE_GT(flat, 0.0);
    BOOST_CHECK_CLOSE(exfilLoss("PEAK"), flat, 1.0);
}

BOOST_AUTO_TEST_SUITE_END()
