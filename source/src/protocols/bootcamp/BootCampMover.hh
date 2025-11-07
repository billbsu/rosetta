// -*- mode:c++;tab-width:2;indent-tabs-mode:t;show-trailing-whitespace:t;rm-trailing-spaces:t -*-
// vi: set ts=2 noet:
//
// (c) Copyright Rosetta Commons Member Institutions.
// (c) This file is part of the Rosetta software suite and is made available under license.
// (c) The Rosetta software is developed by the contributing members of the Rosetta Commons.
// (c) For more information, see http://www.rosettacommons.org. Questions about this can be
// (c) addressed to University of Washington CoMotion, email: license@uw.edu.

/// @file protocols/bootcamp/BootCampMover.hh
/// @brief basic mover during bootcamp
/// @author billbsu (billbsu@g.ucla.edu)

#ifndef INCLUDED_protocols_bootcamp_BootCampMover_HH
#define INCLUDED_protocols_bootcamp_BootCampMover_HH

// Unit headers
#include <protocols/bootcamp/BootCampMover.fwd.hh>
#include <protocols/moves/Mover.hh>
#include <protocols/moves/MonteCarlo.fwd.hh>
#include <protocols/moves/MonteCarlo.hh>
#include <protocols/moves/PyMOLMover.fwd.hh>
#include <protocols/moves/PyMOLMover.hh>
#include <protocols/bootcamp/fold_tree_from_ss.hh>
#include <protocols/loops/Loop.hh>
#include <protocols/loops/loop_closure/ccd/CCDLoopClosureMover.hh>


// Protocol headers
#include <protocols/filters/Filter.fwd.hh>

// Core headers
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

// Basic/Utility headers
#include <basic/datacache/DataMap.fwd.hh>
#include <basic/options/option.hh>
#include <basic/options/keys/in.OptionKeys.gen.hh>
#include <basic/citation_manager/UnpublishedModuleInfo.fwd.hh>
#include <basic/datacache/DataMap.hh>


#include <utility/vector1.hh>
#include <utility/pointer/owning_ptr.hh>
//numeric headers
#include <numeric/random/random.hh>


namespace protocols {
namespace bootcamp {






///@brief basic mover during bootcamp
class BootCampMover : public protocols::moves::Mover {

public:

	/////////////////////
	/// Constructors  ///
	/////////////////////

	/// @brief Default constructor
	BootCampMover();

	/// @brief Destructor (important for properly forward-declaring smart-pointer members)
	~BootCampMover() override;
	
	/// @brief Copy Constructor
	BootCampMover( BootCampMover const&);

public:

	/////////////////////
	/// Mover Methods ///
	/////////////////////


	/// @brief Apply the mover
	void
	apply( core::pose::Pose & pose ) override;

	void
	show( std::ostream & output = std::cout ) const override;

	core::Real 
	get_temp() const; 
    
	void 
	set_temp(core::Real const &);

	core::scoring::ScoreFunctionOP 
	get_score_function() const;

	std::string
	get_score_function_name() const;
    
	void 
	set_score_function( core::scoring::ScoreFunctionOP & );

	core::kinematics::MoveMapOP 
	get_movemap() const;
    
	void 
	set_movemap( core::kinematics::MoveMapOP new_movemap );

	float
	get_rotation_stdev() const;

	void
	set_rotation_stdev(float new_rotation_stdev);

	int
	get_iters_since_best() const;

	void
	set_iters_since_best(int new_iters_since_best);
	
	int
	get_iters_since_any_improvement() const;

	void
	set_iters_since_any_improvement(int new_iters_since_any_improvement);
	
	int
	get_iters_max() const;

	void 
	set_iters_max(int new_iters_max);


public:

	///////////////////////////////
	/// Rosetta Scripts Support ///
	///////////////////////////////

	/// @brief parse XML tag (to use this Mover in Rosetta Scripts)
	void
	parse_my_tag(
		utility::tag::TagCOP tag,
		basic::datacache::DataMap & data ) override;

	//BootCampMover & operator=( BootCampMover const & src );

	/// @brief required in the context of the parser/scripting scheme
	protocols::moves::MoverOP
	fresh_instance() const override;

	/// @brief required in the context of the parser/scripting scheme
	protocols::moves::MoverOP
	clone() const override;

	std::string
	get_name() const override;

	static
	std::string
	mover_name();

	static
	void
	provide_xml_schema( utility::tag::XMLSchemaDefinition & xsd );

public: //Function overrides needed for the citation manager:

	/// @brief This mover is unpublished.  It returns billbsu as its author.
	void provide_citation_info(basic::citation_manager::CitationCollectionList & citations) const override;

private: // methods

private: // data
	core::Real temp_;
	core::kinematics::MoveMapOP mm_;
	core::scoring::ScoreFunctionOP score_function_;
	core::optimization::AtomTreeMinimizer atm_;
	float rotation_stdev_;
	int iters_since_best_;
	int iters_since_any_improvement_;
	int iters_max_;
};

std::ostream &
operator<<( std::ostream & os, BootCampMover const & mover );

} //bootcamp
} //protocols

#endif //protocols_bootcamp_BootCampMover_HH
