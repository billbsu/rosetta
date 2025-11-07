// -*- mode:c++;tab-width:2;indent-tabs-mode:t;show-trailing-whitespace:t;rm-trailing-spaces:t -*-
// vi: set ts=2 noet:
//
// (c) Copyright Rosetta Commons Member Institutions.
// (c) This file is part of the Rosetta software suite and is made available under license.
// (c) The Rosetta software is developed by the contributing members of the Rosetta Commons.
// (c) For more information, see http://www.rosettacommons.org. Questions about this can be
// (c) addressed to University of Washington CoMotion, email: license@uw.edu.

/// @file protocols/bootcamp/BootCampMover.cc
/// @brief basic mover during bootcamp
/// @author billbsu (billbsu@g.ucla.edu)

// Unit headers
#include <protocols/bootcamp/BootCampMover.hh>
#include <protocols/bootcamp/BootCampMoverCreator.hh>
#include <protocols/jd2/JobDistributor.hh>


// Core headers
#include <core/pose/Pose.hh>

// Basic/Utility headers
#include <basic/Tracer.hh>
#include <utility/tag/Tag.hh>
#include <utility/pointer/memory.hh>

// XSD Includes
#include <utility/tag/XMLSchemaGeneration.hh>
#include <protocols/moves/mover_schemas.hh>

// Citation Manager
#include <utility/vector1.hh>
#include <basic/citation_manager/UnpublishedModuleInfo.hh>



static basic::Tracer TR( "protocols.bootcamp.BootCampMover" );

namespace protocols {
namespace bootcamp {

	/////////////////////
	/// Constructors  ///
	/////////////////////

/// @brief Default constructor
BootCampMover::BootCampMover():
	protocols::moves::Mover( BootCampMover::mover_name() ){
	this->mm_ = utility::pointer::make_shared< core::kinematics::MoveMap >();
	this->temp_ = 1;
	this->score_function_ = core::scoring::get_score_function();
	this->rotation_stdev_ = 10;
	this->iters_since_best_ = 1000;
	this->iters_since_any_improvement_ = 100;
	this->iters_max_ = 100000;
	(this->mm_)->set_bb( true );
	(this->mm_)->set_chi( true );
	(this->mm_)->set_jump( true );
	//protocols::jd2::JobDistributor::get_instance()->go(this);
}

////////////////////////////////////////////////////////////////////////////////
/// @brief Destructor (important for properly forward-declaring smart-pointer members)
BootCampMover::~BootCampMover(){}


///////////////////////////////////////////////////////////////////////
/// @brief Copy Constructor
BootCampMover::BootCampMover( protocols::bootcamp::BootCampMover const & original ) : protocols::moves::Mover(original) {
	this->rotation_stdev_ = original.get_rotation_stdev();
	this->iters_since_best_ = original.get_iters_since_best();
	this->iters_since_any_improvement_ = original.get_iters_since_any_improvement();
	this->iters_max_ = original.get_iters_max();
	this->temp_ = original.get_temp();

	// //(this->mm_)->import(*(original.get_movemap()));
	this->mm_ = (original.get_movemap())->clone();
	this->score_function_ = (original.get_score_function())->clone();
	

}


////////////////////////////////////////////////////////////////////////////////
	/// Mover Methods ///
	/////////////////////

/// @brief Apply the mover
void
BootCampMover::apply( core::pose::Pose& mypose){

	core::kinematics::FoldTree my_ft = protocols::bootcamp::fold_tree_from_ss(mypose);
	core::Size pose_size = mypose.size();
	mypose.fold_tree(my_ft);
	std::map<core::Size, protocols::loops::Loop> loop_map = protocols::bootcamp::get_possible_loops_from_fold_tree(my_ft, pose_size);
	core::pose::correctly_add_cutpoint_variants(mypose);

	
	
	score_function_->set_weight(core::scoring::ScoreType::linear_chainbreak, 1);
	protocols::moves::MonteCarlo my_mont(mypose, *score_function_, this->temp_);
	
	
	

	
	core::optimization::MinimizerOptions min_opts( "lbfgs_armijo_atol", 0.01, true );
	
	

	int num_iters = 0;
	int num_rejections = 0;
	float energy_sum = 0;
	core::pose::Pose copy_pose;
	int iters_since_best = 0;
	int iters_since_any_improvement = 0;
	core::kinematics::Edge randres_edge;
	protocols::loops::Loop ccd_loop;
	core::Size edge_start;
	core::Size edge_stop;
	protocols::loops::loop_closure::ccd::CCDLoopClosureMover ccd;
	ccd.movemap(this->mm_);

	std::cout << "CUTS: ";
    for (const auto& pair : loop_map) {
        std::cout << pair.first << " ";
    }
    std::cout << std::endl;

	while (num_iters < this->iters_max_ && iters_since_best < this->iters_since_best_ && iters_since_any_improvement < this->iters_since_any_improvement_) {
		core::Size randres = static_cast< core::Size > (numeric::random::uniform() * pose_size + 1);
		core::Real pert1 = numeric::random::gaussian()*rotation_stdev_;
		core::Real pert2 = numeric::random::gaussian()*rotation_stdev_;
		core::Real orig_phi = mypose.phi(randres);
		core::Real orig_psi = mypose.psi(randres);
		mypose.set_phi(randres, orig_phi + pert1);
		mypose.set_psi(randres, orig_psi + pert2);
		

		if (! my_ft.is_jump_point(randres) ) {

			randres_edge = my_ft.get_residue_edge(randres);
			edge_start = randres_edge.start();
			edge_stop = randres_edge.stop();
			
			if (!(edge_stop == 1 || edge_stop == pose_size)){
				if (edge_start > edge_stop) {
					ccd_loop = loop_map[edge_stop - 1];
				} else {
					ccd_loop = loop_map[edge_stop];
				}

				ccd.loop(ccd_loop);
				ccd.apply(mypose);
			}


		
			
		}

		core::pack::task::PackerTaskOP repack_task = core::pack::task::TaskFactory::create_packer_task(mypose);
		repack_task->restrict_to_repacking();
		core::pack::pack_rotamers( mypose, *score_function_, repack_task );

		copy_pose = mypose;
		atm_.run( copy_pose, *mm_, *score_function_, min_opts );
		mypose = copy_pose;

		my_mont.boltzmann(mypose);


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
		std::cout<<score_function_->score(mypose) << std::endl;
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
	mypose = best_pose;
	std::cout << "=======================================================" << std::endl;
	std::cout << "BEST SCORE: " << best_score << std::endl;
	std::cout << "=======================================================" << std::endl;
	

	

}

core::Real 
BootCampMover::get_temp() const {
	return this->temp_;
} 

void 
BootCampMover::set_temp(core::Real const & temperature) {
	this->temp_ = temperature;
}

core::scoring::ScoreFunctionOP 
BootCampMover::get_score_function() const {
	return score_function_;
}

std::string
BootCampMover::get_score_function_name() const {
	return score_function_->get_name();
}

void 
BootCampMover::set_score_function( core::scoring::ScoreFunctionOP & sfxn) {
	this->score_function_ = sfxn;
}

core::kinematics::MoveMapOP 
BootCampMover::get_movemap() const {
	return this->mm_;
}

void 
BootCampMover::set_movemap( core::kinematics::MoveMapOP new_movemap ) {
	this->mm_ = new_movemap;
}

float
BootCampMover::get_rotation_stdev() const {
	return this->rotation_stdev_;
}

void
BootCampMover::set_rotation_stdev(float new_rotation_stdev) {
	this->rotation_stdev_ = new_rotation_stdev;
}

int
BootCampMover::get_iters_since_best() const {
	return this->iters_since_best_;
}

void
BootCampMover::set_iters_since_best(int new_iters_since_best) {
	this->iters_since_best_ = new_iters_since_best;
}

int
BootCampMover::get_iters_since_any_improvement() const {
	return this->iters_since_any_improvement_;
}

void
BootCampMover::set_iters_since_any_improvement(int new_iters_since_any_improvement) {
	this->iters_since_any_improvement_ = new_iters_since_any_improvement;
}

int
BootCampMover::get_iters_max() const {
	return this->iters_max_;
}

void 
BootCampMover::set_iters_max(int new_iters_max) {
	this->iters_max_ = new_iters_max;
}


////////////////////////////////////////////////////////////////////////////////
/// @brief Show the contents of the Mover
void
BootCampMover::show(std::ostream & output) const
{
	protocols::moves::Mover::show(output);
}

////////////////////////////////////////////////////////////////////////////////
	/// Rosetta Scripts Support ///
	///////////////////////////////

/// @brief parse XML tag (to use this Mover in Rosetta Scripts)
void
BootCampMover::parse_my_tag(
	utility::tag::TagCOP tag,
	basic::datacache::DataMap& data
) {
	if (tag->hasOption("temp")){
		temp_ = tag->getOption<core::Real>("temp");
	}
	if (tag->hasOption("rotation_stdev")){
		rotation_stdev_ = tag->getOption<float>("rotation_stdev");
	}
	if (tag->hasOption("iters_since_best")){
		iters_since_best_ = tag->getOption<int>("iters_since_best");
	}
	if (tag->hasOption("iters_since_any_improvement")){
		iters_since_any_improvement_ = tag->getOption<int>("iters_since_any_improvement");
	}
	if (tag->hasOption("iters_max")){
		iters_max_ = tag->getOption<int>("iters_max");
	}
	if (tag->hasOption("score_function_name")){
		std::string score_function_name = tag->getOption<std::string>("score_function_name");
		this->score_function_ = core::scoring::ScoreFunctionFactory::create_score_function(score_function_name);
	}
	if (tag->hasOption("score_function_obj_name")){
		std::string score_function_obj_name = tag->getOption<std::string>("score_function_obj_name");
		// i went through like 9 files to get this next line
		this->score_function_ = data.get_ptr< core::scoring::ScoreFunction >( "score_function_obj_name", score_function_obj_name );
	}	
	

}
void BootCampMover::provide_xml_schema( utility::tag::XMLSchemaDefinition & xsd )
{

	using namespace utility::tag;
	AttributeList attlist;
	attlist
		+XMLSchemaAttribute("temp", xsct_real , "temperature for montecarlo-metropolis criterion. defaults to 1")
		+XMLSchemaAttribute("rotation_stdev", xsct_real , "phi and psi rotation stdev from gaussian, in angstroms, default 10")
		+XMLSchemaAttribute("iters_since_best", xs_integer , "#iterations to go without finding a new best structure before stopping, default 1000")
		+XMLSchemaAttribute("iters_since_any_improvement", xs_integer , "#iterations to go without any improvement before stopping, default 100")
		+XMLSchemaAttribute("iters_max", xs_integer , "max #iterations, default 100000")
		+XMLSchemaAttribute("score_function_name", xs_string, "assign score function by name found in database/scoring/weights")
		+XMLSchemaAttribute("score_function_obj_name", xs_string, "assign score function by name of object")
		;
	//here you should write code to describe the XML Schema for the class.  If it has only attributes, simply fill the probided AttributeList.

	protocols::moves::xsd_type_definition_w_attributes( xsd, mover_name(), "basic mover during bootcamp", attlist );
}


////////////////////////////////////////////////////////////////////////////////
/// @brief required in the context of the parser/scripting scheme
protocols::moves::MoverOP
BootCampMover::fresh_instance() const
{
	return utility::pointer::make_shared< BootCampMover >();
}

/// @brief required in the context of the parser/scripting scheme
protocols::moves::MoverOP
BootCampMover::clone() const
{
	return utility::pointer::make_shared< BootCampMover >( *this );
}

std::string BootCampMover::get_name() const {
	return mover_name();
}

std::string BootCampMover::mover_name() {
	return "BootCampMover";
}



/////////////// Creator ///////////////

protocols::moves::MoverOP
BootCampMoverCreator::create_mover() const
{
	return utility::pointer::make_shared< BootCampMover >();
}

std::string
BootCampMoverCreator::keyname() const
{
	return BootCampMover::mover_name();
}

void BootCampMoverCreator::provide_xml_schema( utility::tag::XMLSchemaDefinition & xsd ) const
{
	BootCampMover::provide_xml_schema( xsd );
}

/// @brief This mover is unpublished.  It returns billbsu as its author.
void
BootCampMover::provide_citation_info(basic::citation_manager::CitationCollectionList & citations ) const {
	citations.add(
		utility::pointer::make_shared< basic::citation_manager::UnpublishedModuleInfo >(
		"BootCampMover", basic::citation_manager::CitedModuleType::Mover,
		"billbsu",
		"TODO: institution",
		"billbsu@g.ucla.edu",
		"Wrote the BootCampMover."
		)
	);
}


////////////////////////////////////////////////////////////////////////////////
	/// private methods ///
	///////////////////////


std::ostream &
operator<<( std::ostream & os, BootCampMover const & mover )
{
	mover.show(os);
	return os;
}


} //bootcamp
} //protocols
