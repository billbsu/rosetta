// -*- mode:c++;tab-width:2;indent-tabs-mode:t;show-trailing-whitespace:t;rm-trailing-spaces:t -*-
// vi: set ts=2 noet:
//
// (c) Copyright Rosetta Commons Member Institutions.
// (c) This file is part of the Rosetta software suite and is made available under license.
// (c) The Rosetta software is developed by the contributing members of the Rosetta Commons.
// (c) For more information, see http://www.rosettacommons.org. Questions about this can be
// (c) addressed to University of Washington CoMotion, email: license@uw.edu.

/// @file  protocols/bootcamp/BootCampMover.cxxtest.hh
/// @brief  test for boot camp mover
/// @author billbsu (billbsu@g.ucla.edu)


// Test headers
#include <test/UMoverTest.hh>
#include <test/UTracer.hh>
#include <cxxtest/TestSuite.h>
#include <test/util/pose_funcs.hh>
#include <test/core/init_util.hh>

// Project Headers
#include <protocols/moves/MoverFactory.hh>
#include <protocols/bootcamp/BootCampMover.hh>


// Core Headers
#include <core/pose/Pose.hh>
#include <core/import_pose/import_pose.hh>
#include <core/scoring/ScoreFunctionFactory.hh>
#include <core/scoring/ScoreFunction.hh>

// Utility, etc Headers
#include <basic/Tracer.hh>
#include <utility/tag/Tag.hh>
#include <util/rosettascripts.hh>
#include <basic/datacache/DataMap.hh>


static basic::Tracer TR("BootCampMover");


class BootCampMover : public CxxTest::TestSuite {
	//Define Variables

public:

	void setUp() {
		core_init();
		// protocols::moves::MoverOP base_mover_op =  protocols::moves::MoverFactory::get_instance()->newMover("BootCampMover");
		// protocols::bootcamp::BootCampMoverOP bcm_op = utility::pointer::dynamic_pointer_cast<protocols::bootcamp::BootCampMover> (base_mover_op);
		core::scoring::ScoreFunctionOP sfxn = core::scoring::ScoreFunctionOP( new core::scoring::ScoreFunction );
		// data.add( "score_function_obj_name" , "testing123", sfxn );

	}

	void tearDown() {
		// base_mover_op = nullptr;
		// bcm_op = nullptr;
		// sfxn = nullptr;

	}

	void test_mover_creator() {

		protocols::moves::MoverOP base_mover_op =  protocols::moves::MoverFactory::get_instance()->newMover("BootCampMover");
		protocols::bootcamp::BootCampMoverOP bcm_op = utility::pointer::dynamic_pointer_cast<protocols::bootcamp::BootCampMover> (base_mover_op);
		basic::datacache::DataMap data;
		core::scoring::ScoreFunctionOP sfxn = core::scoring::ScoreFunctionOP( new core::scoring::ScoreFunction );
		data.add( "score_function_obj_name" , "testing123", sfxn );

		TS_ASSERT(bcm_op != nullptr)
	}


	void test_tag_iter() {

		protocols::moves::MoverOP base_mover_op =  protocols::moves::MoverFactory::get_instance()->newMover("BootCampMover");
		protocols::bootcamp::BootCampMoverOP bcm_op = utility::pointer::dynamic_pointer_cast<protocols::bootcamp::BootCampMover> (base_mover_op);
		basic::datacache::DataMap data;
		core::scoring::ScoreFunctionOP sfxn = core::scoring::ScoreFunctionOP( new core::scoring::ScoreFunction );
		data.add( "score_function_obj_name" , "testing123", sfxn );


		utility::tag::TagCOP tag = tagptr_from_string("<BootCampMover name=\"test\" iters_since_best=\"5\"  iters_max=\"10\" iters_since_any_improvement=\"2\" />");
		bcm_op->parse_my_tag(tag, data);
		TS_ASSERT(bcm_op->get_iters_since_best() == 5);
		TS_ASSERT(bcm_op->get_iters_max() == 10);
		TS_ASSERT(bcm_op->get_iters_since_any_improvement() == 2);
	}

	void test_tag_scorefunction() {

		protocols::moves::MoverOP base_mover_op =  protocols::moves::MoverFactory::get_instance()->newMover("BootCampMover");
		protocols::bootcamp::BootCampMoverOP bcm_op = utility::pointer::dynamic_pointer_cast<protocols::bootcamp::BootCampMover> (base_mover_op);
		basic::datacache::DataMap data;
		core::scoring::ScoreFunctionOP sfxn = core::scoring::ScoreFunctionOP( new core::scoring::ScoreFunction );
		data.add( "score_function_obj_name" , "testing123", sfxn );


		utility::tag::TagCOP tag = tagptr_from_string("<BootCampMover name=\"test\" score_function_name=\"ref2015\" />");
		bcm_op->parse_my_tag(tag, data);
		TS_ASSERT(bcm_op->get_score_function_name() == "ref2015");

		tag = tagptr_from_string("<BootCampMover name=\"test\" score_function_obj_name=\"testing123\" />");
		bcm_op->parse_my_tag(tag, data);
		TS_ASSERT_EQUALS(sfxn, bcm_op->get_score_function());
	}

	private:
		// protocols::moves::MoverOP base_mover_op;
		// protocols::bootcamp::BootCampMoverOP bcm_op;
		// core::scoring::ScoreFunctionOP sfxn;
		// basic::datacache::DataMap data;


};
