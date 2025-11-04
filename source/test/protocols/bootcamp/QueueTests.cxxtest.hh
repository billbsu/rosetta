// -*- mode:c++;tab-width:2;indent-tabs-mode:t;show-trailing-whitespace:t;rm-trailing-spaces:t -*-
// vi: set ts=2 noet:
//
// (c) Copyright Rosetta Commons Member Institutions.
// (c) This file is part of the Rosetta software suite and is made available under license.
// (c) The Rosetta software is developed by the contributing members of the Rosetta Commons.
// (c) For more information, see http://www.rosettacommons.org. Questions about this can be
// (c) addressed to University of Washington CoMotion, email: license@uw.edu.

/// @file  protocols/bootcamp/QueueTests.cxxtest.hh
/// @brief  test queue class in protocols/bootcamp
/// @author billbsu (billbsu@g.ucla.edu)


// Test headers
#include <test/UMoverTest.hh>
#include <test/UTracer.hh>
#include <cxxtest/TestSuite.h>
#include <test/util/pose_funcs.hh>
#include <test/core/init_util.hh>

// Project Headers
#include <protocols/bootcamp/Queue.hh>

// Core Headers
#include <core/pose/Pose.hh>
#include <core/import_pose/import_pose.hh>

// Utility, etc Headers
#include <basic/Tracer.hh>

static basic::Tracer TR("QueueTests");


class QueueTests : public CxxTest::TestSuite {
	//Define Variables

public:

	void setUp() {
		core_init();
		q_ = protocols::bootcamp::QueueOP(new protocols::bootcamp::Queue() );

	}

	void tearDown() {
		q_ = 0;

	}


	void test_first() {
		TS_TRACE( "Running my first unit test!" );
    	TS_ASSERT( true );

	}

	void test_enqueue() {
		TS_TRACE("======TEST 1: Enqueue strings \"first\", \"second\", \"third\"======");
		q_->enqueue("first");
		q_->enqueue("second");
		q_->enqueue("third");
		TS_ASSERT_EQUALS(q_->dequeue(), "first"); //because of how this class is constructed, it's impossible to test enqueue without dequeing and vice versa
		TS_ASSERT_EQUALS(q_->dequeue(), "second");
		TS_ASSERT_EQUALS(q_->dequeue(), "third");
	}

	void test_is_empty() {
		TS_TRACE("======TEST 3: Test Emptiness======");
		TS_ASSERT(q_->is_empty());

		TS_TRACE("======TEST 4: Test Non-emptiness======");
		q_->enqueue("first");
		TS_ASSERT(! q_->is_empty()); 

	}

	void test_dequeue() {
		TS_TRACE("======TEST 5: Dequeue strings \"first\", \"second\", \"third\"======");
		q_->enqueue("first");
		q_->enqueue("second");
		q_->enqueue("third");
		TS_ASSERT_EQUALS(q_->dequeue(), "first");
		TS_ASSERT_EQUALS(q_->dequeue(), "second");
		TS_ASSERT_EQUALS(q_->dequeue(), "third");
		
		TS_TRACE("======TEST 6: Dequeue called on empty queue======");
		TS_TRACE("Should print:"); //can i capture the error message?
		TS_TRACE("Cannot remove an element from an empty queue");
		TS_ASSERT_THROWS_ANYTHING(q_->dequeue());
	
	}

	void test_size() {
		TS_TRACE("======TEST 7: Size of Empty Queue======");
		TS_ASSERT_EQUALS(q_->size(), 0);

		TS_TRACE("======TEST 8: Size of Queue with 1 item======");
		q_->enqueue("first");
		TS_ASSERT_EQUALS(q_->size(), 1);
		
		TS_TRACE("======TEST 9: Size of Queue with 5 items======");
		q_->enqueue("second");
		q_->enqueue("third");
		q_->enqueue("fourth");
		q_->enqueue("fifth");
		TS_ASSERT_EQUALS(q_->size(), 5);


	}

	private:
		protocols::bootcamp::QueueOP q_;





};
