// -*- mode:c++;tab-width:2;indent-tabs-mode:t;show-trailing-whitespace:t;rm-trailing-spaces:t -*-
// vi: set ts=2 noet:
//
// (c) Copyright Rosetta Commons Member Institutions.
// (c) This file is part of the Rosetta software suite and is made available under license.
// (c) The Rosetta software is developed by the contributing members of the Rosetta Commons.
// (c) For more information, see http://www.rosettacommons.org. Questions about this can be
// (c) addressed to University of Washington CoMotion, email: license@uw.edu.

/// @file   test/protocols/match/ProteinSCSampler.cxxtest.hh
/// @brief
/// @author Andrew Leaver-Fay (aleaverfay@gmail.com)

#include <iostream>
#include <vector>
#include <array>

// Test headers
#include <cxxtest/TestSuite.h>

#include <utility/vector1.hh>

#include <test/util/pose_funcs.hh>
#include <test/core/init_util.hh>

// Utility headers

/// Project headers
#include <core/types.hh>
#include <core/kinematics/FoldTree.hh>
#include <core/pose/Pose.hh>
#include <core/scoring/dssp/Dssp.hh>

// C++ headers

//Auto Headers
#include <core/pack/dunbrack/DunbrackRotamer.hh>

#include <protocols/bootcamp/fold_tree_from_ss.hh>


// --------------- Test Class --------------- //

class FoldTreeFromSSTests : public CxxTest::TestSuite {

public:


	// --------------- Fixtures --------------- //

	// Define a test fixture (some initial state that several tests share)
	// In CxxTest, setUp()/tearDown() are executed around each test case. If you need a fixture on the test
	// suite level, i.e. something that gets constructed once before all the tests in the test suite are run,
	// suites have to be dynamically created. See CxxTest sample directory for example.


	// Shared initialization goes here.
	void setUp() {
		core_init();
	}

	// Shared finalization goes here.
	void tearDown() {
	}


	// --------------- Test Cases --------------- //
	
	void test_dssp_string_parser_1() {
		std::string in_string = "HHHHHHH   HHHHHHHHHHHH      HHHHHHHHHHHHEEEEEEEEEEHHHHHHH EEEEHHH ";
		int correct_mat[7][2] = {{1,7},{11,22},{29,40},{41,50},{51,57},{59,62},{63,65}};
		utility::vector1< std::pair< core::Size, core::Size > > correct_pairs = protocols::bootcamp::arr_to_vector_pairs(correct_mat,7);
		utility::vector1< std::pair< core::Size, core::Size > > out_pairs = protocols::bootcamp::identify_secondary_structure_spans(in_string);
		TS_ASSERT_EQUALS(correct_pairs, out_pairs);
		
	}

	void test_dssp_string_parser_2() {
		std::string in_string = "EEEEEEEEE EEEEEEEE EEEEEEEEE H EEEEE H H H EEEEEEEE";
		int correct_mat[9][2] = {{1,9},{11,18},{20,28},{30,30},{32,36},{38,38},{40,40}, {42,42}, {44,51}};
		utility::vector1< std::pair< core::Size, core::Size > > correct_pairs = protocols::bootcamp::arr_to_vector_pairs(correct_mat,9);
		utility::vector1< std::pair< core::Size, core::Size > > out_pairs = protocols::bootcamp::identify_secondary_structure_spans(in_string);
		TS_ASSERT_EQUALS(correct_pairs, out_pairs);
		
	}





	void test_ignore() {
		std::string in_string = "   EEEEE   HHHHHHHH  EEEEE   IGNOR EEEEEE   HHHHHHHHHHH  EEEEE  HHHH   ";
		int correct_mat[7][2] = {{4,8},{12,19},{22,26},{36,41},{45,55},{58,62},{65,68}};
		utility::vector1< std::pair< core::Size, core::Size > > correct_pairs = protocols::bootcamp::arr_to_vector_pairs(correct_mat,7);
		utility::vector1< std::pair< core::Size, core::Size > > out_pairs = protocols::bootcamp::identify_secondary_structure_spans(in_string);
		TS_ASSERT_EQUALS(correct_pairs, out_pairs);
		
	}

	void test_ft_from_string_1() {
		std::string in_string = "   EEEEEEE    EEEEEEE         EEEEEEEEE    EEEEEEEEEE   HHHHHH         EEEEEEEEE         EEEEE     ";
		core::kinematics::FoldTree ft = protocols::bootcamp::fold_tree_from_dssp_string(in_string, in_string.length());
		TS_ASSERT(ft.check_fold_tree())
		int correct_mat[38][3] = {{7,1,-1},{7,10,-1},{7,12,1},{12,11,-1},{12,14,-1},{7,18,2},{18,15,-1},{18,21,-1}, {7,26,3}, {26,22,-1},{26,30,-1},{7,35,4},{35,31,-1},{35,39,-1},{7,41,5},{41,40,-1},{41,43,-1},{7,48,6},{48,44,-1},{48,53,-1},{7,55,7},{55,54,-1},{55,56,-1},{7,59,8},{59,57,-1},{59,62,-1},{7,67,9},{67,63,-1},{67,71,-1},{7,76,10},{76,72,-1},{76,80,-1},{7,85,11},{85,81,-1}, {85,89,-1}, {7,92,12}, {92,90,-1},{92,99,-1}};
		int j = 0;
		for (std::vector<core::kinematics::Edge>::const_iterator edge = ft.begin(); edge < ft.end(); edge++) {
			// std::cout << "==========================================" << std::endl;
			// std::cout << "{"<<edge->start() << "," << edge->stop() << "," << edge->label() << "}" << std::endl;
			// std::cout << correct_mat[j] << std::endl;
			TS_ASSERT((int) edge->start() == correct_mat[j][0]);
			TS_ASSERT((int) edge->stop() == correct_mat[j][1]);
			TS_ASSERT(edge->label() == correct_mat[j][2]);

			j++;
		}
	}

	void test_ft_from_pdb() {
		core::pose::Pose test_pose = create_test_in_pdb_pose();
		core::kinematics::FoldTree ft = protocols::bootcamp::fold_tree_from_ss(test_pose);
		TS_ASSERT(ft.check_fold_tree());
	}





	


};
