// -*- mode:c++;tab-width:2;indent-tabs-mode:t;show-trailing-whitespace:t;rm-trailing-spaces:t -*-
// vi: set ts=2 noet:
//
// (c) Copyright Rosetta Commons Member Institutions.
// (c) This file is part of the Rosetta software suite and is made available under license.
// (c) The Rosetta software is developed by the contributing members of the Rosetta Commons.
// (c) For more information, see http://www.rosettacommons.org. Questions about this can be
// (c) addressed to University of Washington UW TechTransfer, email: license@u.washington.edu.

#include <iostream>

#include <devel/init.hh>

#include <utility/vector1.hh>
#include <utility/pointer/owning_ptr.hh>

#include <basic/options/option.hh>
#include <basic/options/keys/in.OptionKeys.gen.hh>

#include <core/import_pose/import_pose.hh>
#include <core/pose/Pose.hh>
#include <core/scoring/ScoreFunction.fwd.hh>
#include <core/scoring/ScoreFunction.hh>
#include <core/scoring/ScoreType.hh>
#include <core/scoring/ScoreFunctionFactory.hh>
#include <core/pack/task/PackerTask.fwd.hh>
#include <core/pack/task/PackerTask.hh>
#include <core/pack/task/TaskFactory.hh>
#include <core/pack/pack_rotamers.hh>
#include <core/kinematics/MoveMap.hh>
#include <core/kinematics/FoldTree.hh>
#include <core/optimization/MinimizerOptions.hh>
#include <core/optimization/AtomTreeMinimizer.hh>
#include <core/pose/variant_util.hh>


#include <numeric/random/random.hh>

#include <protocols/moves/MonteCarlo.fwd.hh>
#include <protocols/moves/MonteCarlo.hh>
#include <protocols/moves/PyMOLMover.fwd.hh>
#include <protocols/moves/PyMOLMover.hh>
#include <protocols/bootcamp/fold_tree_from_ss.hh>

int main( int argc, char** argv) {
	devel::init( argc, argv );
	utility::vector1< std::string > filenames = basic::options::option[ basic::options::OptionKeys::in::file::s ].value();
	if ( filenames.size() > 0 ) {
	std::cout << "You entered: " << filenames[ 1 ] << " as the PDB file to be read" << std::endl;
	} else {
		std::cout << "You didn’t provide a PDB file with the -in::file::s option" << std::endl;
		return 1;
	}
	
	core::pose::PoseOP mypose = core::import_pose::pose_from_file(filenames[1]);
	core::kinematics::FoldTree my_ft = protocols::bootcamp::fold_tree_from_ss(*mypose);
	mypose->fold_tree(my_ft);
	core::pose::correctly_add_cutpoint_variants(*mypose);
	
	core::scoring::ScoreFunctionOP sfxn = core::scoring::get_score_function();
	sfxn->set_weight(core::scoring::ScoreType::linear_chainbreak, 1);
	protocols::moves::MonteCarlo my_mont(*mypose, *sfxn, 1);

	protocols::moves::PyMOLObserverOP the_observer = protocols::moves::AddPyMOLObserver(*mypose);
	
	core::Size pose_size = mypose->size();
	

	core::kinematics::MoveMap mm;
	mm.set_bb( true );
	mm.set_chi( true );
	mm.set_jump( true );
	core::optimization::MinimizerOptions min_opts( "lbfgs_armijo_atol", 0.01, true );
	core::optimization::AtomTreeMinimizer atm;
	

	int num_iters = 0;
	int num_rejections = 0;
	float energy_sum = 0;
	core::pose::Pose copy_pose;
	int iters_since_best = 0;
	int iters_since_any_improvement = 0;

	while (iters_since_best < 10000 and iters_since_any_improvement < 1000) {
		core::Size randres = static_cast< core::Size > (numeric::random::uniform() * pose_size + 1);
		core::Real pert1 = numeric::random::gaussian()*10;
		core::Real pert2 = numeric::random::gaussian()*10;
		core::Real orig_phi = mypose->phi(randres);
		core::Real orig_psi = mypose->psi(randres);
		mypose->set_phi(randres, orig_phi + pert1);
		mypose->set_psi(randres, orig_psi + pert2);
		
	
		
		core::pack::task::PackerTaskOP repack_task = core::pack::task::TaskFactory::create_packer_task(*mypose);
		repack_task->restrict_to_repacking();
		core::pack::pack_rotamers( *mypose, *sfxn, repack_task );

		copy_pose = *mypose;
		atm.run( copy_pose, mm, *sfxn, min_opts );
		*mypose = copy_pose;

		my_mont.boltzmann(*mypose);

		the_observer->pymol().apply(*mypose);

		if (my_mont.mc_accepted() == 3) {
			iters_since_best = 0;
			iters_since_any_improvement = 0;
		} else if(my_mont.mc_accepted() == 2) {
			iters_since_any_improvement = 0;
			iters_since_best++;
		} else if (my_mont.mc_accepted() == 0) {
			num_rejections++;

		} else {
			iters_since_any_improvement++;
			iters_since_best++;
		}
		std::cout<<sfxn->score(*mypose) << std::endl;
		// std::cout << iters_since_best << std::endl;
		
		energy_sum += my_mont.last_score(); 
		num_iters++;
		
		if (num_iters % 100 == 0) {
			float rejection_rate = num_rejections / 100.0;
			float average_energy = energy_sum / 100.0;
			std::cout << "rejection rate: " << rejection_rate << std::endl;
			std::cout << "average_energy: " << average_energy << std::endl; 
			num_rejections = 0;
			energy_sum = 0;

		}

	}
	core::pose::Pose best_pose = my_mont.lowest_score_pose();
	core::Real best_score = my_mont.lowest_score();
	std::cout << best_score << std::endl;


	return 0;
} 

