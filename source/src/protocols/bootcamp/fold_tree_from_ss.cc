// -*- mode:c++;tab-width:2;indent-tabs-mode:t;show-trailing-whitespace:t;rm-trailing-spaces:t -*-
// vi: set ts=2 noet:
//
// (c) Copyright Rosetta Commons Member Institutions.
// (c) This file is part of the Rosetta software suite and is made available under license.
// (c) The Rosetta software is developed by the contributing members of the Rosetta Commons.
// (c) For more information, see http://www.rosettacommons.org. Questions about this can be
// (c) addressed to University of Washington CoMotion, email: license@uw.edu.

#include <protocols/bootcamp/fold_tree_from_ss.hh>

namespace protocols {
namespace bootcamp {
    utility::vector1< std::pair< core::Size, core::Size > >
	arr_to_vector_pairs(int arr[][2], int row_size) {
		utility::vector1<std::pair< core::Size,core::Size>> out_vec;
		for (int i {0}; i < row_size; i++) {
			out_vec.push_back(std::pair<core::Size, core::Size> (arr[i][0], arr[i][1]));
		}
        std::cout << std::endl;
		return out_vec;
	}
	utility::vector1< std::pair< core::Size, core::Size > >
	identify_secondary_structure_spans( std::string const & ss_string )	{
		utility::vector1< std::pair< core::Size, core::Size > > ss_boundaries;
		core::Size strand_start = -1;
		for ( core::Size ii = 0; ii < ss_string.size(); ++ii ) {
			if ( ss_string[ ii ] == 'E' || ss_string[ ii ] == 'H'  ) {
			if ( int( strand_start ) == -1 ) {
				strand_start = ii;
			} else if ( ss_string[ii] != ss_string[strand_start] ) {
				ss_boundaries.push_back( std::make_pair( strand_start+1, ii ) );
				strand_start = ii;
			}
			} else {
			if ( int( strand_start ) != -1 ) {
				ss_boundaries.push_back( std::make_pair( strand_start+1, ii ) );
				strand_start = -1;
			}
			}
		}
		if ( int( strand_start ) != -1 ) {
			// last residue was part of a ss-eleemnt                                                                                                                                
			ss_boundaries.push_back( std::make_pair( strand_start+1, ss_string.size() ));
		}
		for ( core::Size ii = 1; ii <= ss_boundaries.size(); ++ii ) {
			std::cout << "SS Element " << ii << " from residue "
			<< ss_boundaries[ ii ].first << " to "
			<< ss_boundaries[ ii ].second << std::endl;
		}
		return ss_boundaries;
	}
	
	void
	add_edge_verify (core::kinematics::FoldTree& ft, int start, int end, int num_jumps) {
		if(start != end) {
			ft.add_edge(start, end, num_jumps);
		}
	}
	
    core::kinematics::FoldTree
	fold_tree_from_dssp_string(std::string dssp_string, core::Size num_residues) {
		core::kinematics::FoldTree ft;
		utility::vector1< std::pair< core::Size, core::Size > > sse_vector = identify_secondary_structure_spans(dssp_string);
		std::vector<std::array<int, 4>> segments;

		
		
		int first_sse_start = (int) sse_vector[1].first;
		int first_sse_end = (int) sse_vector[1].second;
		int first_sse_mid = (int) (first_sse_start + first_sse_end) /2 ;
		add_edge_verify(ft,first_sse_mid,1,core::kinematics::Edge::PEPTIDE);
		if (sse_vector.size() > 1) {
			add_edge_verify(ft, first_sse_mid,first_sse_end,core::kinematics::Edge::PEPTIDE);
		} else {
			add_edge_verify(ft, first_sse_mid, num_residues, core::kinematics::Edge::PEPTIDE);
		}
		int last_end = first_sse_end;
		int num_jump_edges = 0;
		for (int i {2}; i <= (int) sse_vector.size(); i++) {
			int sse_start = (int) sse_vector[i].first;
			int sse_end = (int) sse_vector[i].second;
			int sse_mid = (int) (sse_start + sse_end) /2 ;
			int pep_start = last_end + 1;
			int pep_end = sse_start - 1;
			int pep_mid = (int) (pep_start+pep_end)/2;
			if (last_end + 1 != sse_start) { //if they are equal, there is no loop region
				add_edge_verify(ft, first_sse_mid, pep_mid, ++num_jump_edges);
				add_edge_verify(ft, pep_mid,pep_start, core::kinematics::Edge::PEPTIDE);
				add_edge_verify(ft, pep_mid, pep_end, core::kinematics::Edge::PEPTIDE);
			}
			
			
			add_edge_verify(ft, first_sse_mid, sse_mid, ++num_jump_edges); //first_sse_mid and sse_mid should never be equal ever
			add_edge_verify(ft, sse_mid,sse_start,core::kinematics::Edge::PEPTIDE);
			if (i == (int) sse_vector.size() ) { //sse_vector.size is gooooofy and unsigned long int. truncation should not hurt here
				add_edge_verify(ft, sse_mid, num_residues, core::kinematics::Edge::PEPTIDE);
			} else {
				add_edge_verify(ft, sse_mid,sse_end, core::kinematics::Edge::PEPTIDE);
			}
			last_end = sse_end;

						
		}

		return ft;

	}
    core::kinematics::FoldTree 
	fold_tree_from_ss(core::pose::Pose pose) {
		core::scoring::dssp::Dssp dssp(pose);
		std::string dssp_string = dssp.get_dssp_secstruct();
		core::Size num_residues = pose.size();
		return fold_tree_from_dssp_string(dssp_string, num_residues);
	}

	std::map<core::Size, protocols::loops::Loop>
	get_possible_loops_from_fold_tree(core::kinematics::FoldTree ft, core::Size num_residues){
		std::map<core::Size, protocols::loops::Loop> loop_map;
		core::Size cutpoint;
		
		for (std::vector<core::kinematics::Edge>::const_iterator edge = ft.begin(); edge < ft.end(); edge++) {
			if (edge->label() > 0) { 
				continue;
			} // jump edge 
			if ((int) edge->stop() == 1 || edge->stop() == num_residues) { continue;} // N-term or C-term edge 
			//edge case was annoying to catch so we're doing it this way instead (don't make assumption that every cutpoint has 2 peptide edges)
			if ( edge->start() > edge->stop()) {
				cutpoint = edge->stop() - 1;
				
			} else {
				cutpoint = edge->stop();
			}
			loop_map[cutpoint] = protocols::loops::Loop(cutpoint - 2, cutpoint+2, cutpoint);

			
			

			
		}
		return(loop_map);
	}

	
}    
}