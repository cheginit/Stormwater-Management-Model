#include <cstdio>
#include <boost/test/unit_test.hpp>

#include "test_solver.hpp"

#define DATA_PATH_INP_END_0013 "fx-nodes_end_time_0013.inp"


// Reads the number of reporting periods from the output file's epilogue.
static int outputPeriods(const char *path)
{
    int n = -1;
    FILE *f = fopen(path, "rb");

    BOOST_REQUIRE(f != NULL);
    BOOST_REQUIRE_EQUAL(0, fseek(f, -12, SEEK_END));
    BOOST_REQUIRE_EQUAL(1u, fread(&n, sizeof(int), 1, f));
    fclose(f);
    return n;
}


BOOST_AUTO_TEST_SUITE(test_duration)

// A run ending at 00:13 with a 1-minute report step saves all 13 periods.
BOOST_AUTO_TEST_CASE(last_report_period_is_saved){
    int error;
    double elapsedTime = 0.0;

    BOOST_REQUIRE_EQUAL(0, swmm_open(DATA_PATH_INP_END_0013, DATA_PATH_RPT, DATA_PATH_OUT));
    BOOST_REQUIRE_EQUAL(0, swmm_start(1));
    do
    {
        error = swmm_step(&elapsedTime);
    }while (elapsedTime != 0 && !error);
    BOOST_REQUIRE_EQUAL(0, error);
    swmm_end();
    swmm_close();
    BOOST_CHECK_EQUAL(13, outputPeriods(DATA_PATH_OUT));
}

// An end time set through the toolkit to 00:15 saves all 15 one-minute periods.
BOOST_AUTO_TEST_CASE(toolkit_end_time_keeps_last_period){
    int error;
    double elapsedTime = 0.0;

    BOOST_REQUIRE_EQUAL(0, swmm_open(DATA_PATH_INP_END_0013, DATA_PATH_RPT, DATA_PATH_OUT));
    BOOST_REQUIRE_EQUAL(0, swmm_setSimulationDateTime(SM_ENDDATE, 2024, 1, 1, 0, 15, 0));
    BOOST_REQUIRE_EQUAL(0, swmm_start(1));
    do
    {
        error = swmm_step(&elapsedTime);
    }while (elapsedTime != 0 && !error);
    BOOST_REQUIRE_EQUAL(0, error);
    swmm_end();
    swmm_close();
    BOOST_CHECK_EQUAL(15, outputPeriods(DATA_PATH_OUT));
}

BOOST_AUTO_TEST_SUITE_END()
