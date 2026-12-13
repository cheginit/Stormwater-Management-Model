/*
 ******************************************************************************
 Project:      OWA SWMM
 Module:       test_paths.cpp
 Description:  tests for the input file path
 ******************************************************************************
*/

#include <boost/test/unit_test.hpp>

#include <string>

#include "test_solver.hpp"

BOOST_AUTO_TEST_SUITE(test_paths)

// The input directory buffer holds MAXFNAME characters, so a longer input
// path must stop at its end (AddressSanitizer reports the overflow).
BOOST_AUTO_TEST_CASE(long_input_path_stays_within_its_buffer){
    std::string inp = "/" + std::string(400, 'd') + "/model.inp";
    BOOST_CHECK_NE(0, swmm_run(inp.c_str(), DATA_PATH_RPT, DATA_PATH_OUT));
}

// A relative input path is resolved by realpath, which needs a PATH_MAX buffer
// (a _FORTIFY_SOURCE build aborts on a shorter one).
BOOST_AUTO_TEST_CASE(relative_input_path_opens){
    BOOST_CHECK_EQUAL(0, swmm_run("fx-nodes_end_time_0013.inp", DATA_PATH_RPT, DATA_PATH_OUT));
}

BOOST_AUTO_TEST_SUITE_END()
