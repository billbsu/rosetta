// -*- mode:c++;tab-width:2;indent-tabs-mode:t;show-trailing-whitespace:t;rm-trailing-spaces:t -*-
// vi: set ts=2 noet:
//
// (c) Copyright Rosetta Commons Member Institutions.
// (c) This file is part of the Rosetta software suite and is made available under license.
// (c) The Rosetta software is developed by the contributing members of the Rosetta Commons.
// (c) For more information, see http://www.rosettacommons.org. Questions about this can be
// (c) addressed to University of Washington CoMotion, email: license@uw.edu.

#ifndef FOLD_TREE_FROM_SS_HH 
#define FOLD_TREE_FROM_SS_HH 

#include <iostream>
#include <vector>
#include <array>
#include <map>

#include <utility/vector1.hh>

#include <core/types.hh>
#include <core/kinematics/FoldTree.hh>
#include <core/pose/Pose.hh>
#include <core/scoring/dssp/Dssp.hh>

#include <core/kinematics/FoldTree.hh>
#include <protocols/loops/Loop.hh>


namespace protocols {
namespace bootcamp {

utility::vector1< std::pair< core::Size, core::Size > >
arr_to_vector_pairs(int arr[][2], int row_size);

utility::vector1< std::pair< core::Size, core::Size > >
identify_secondary_structure_spans( std::string const & ss_string );

void
add_edge_verify(core::kinematics::FoldTree& ft, int start, int end, int num_jumps);

core::kinematics::FoldTree
fold_tree_from_dssp_string(std::string dssp_string, core::Size num_residues);

core::kinematics::FoldTree 
fold_tree_from_ss(core::pose::Pose pose);

std::map<core::Size, protocols::loops::Loop>
get_possible_loops_from_fold_tree(core::kinematics::FoldTree ft, core::Size num_residues);



}
}






#endif