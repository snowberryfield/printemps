/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_PREPROCESS_PREPROCESS_H__
#define PRINTEMPS_PREPROCESS_PREPROCESS_H__

namespace printemps::model {
/*****************************************************************************/
template <class T_Variable, class T_Expression>
class Model;
}  // namespace printemps::model

#include "verifier.h"

#include "size_reducer/abstract_problem_size_reducer_result.h"
#include "size_reducer/problem_size_reducer_result.h"
#include "size_reducer/problem_reduction_action.h"
#include "size_reducer/problem_reduction_message.h"
#include "size_reducer/problem_size_reducer_basic.h"
#include "size_reducer/special/duplicated_constraint_remover.h"
#include "size_reducer/special/implicit_equality_constraint_extractor.h"
#include "size_reducer/special/redundant_set_constraint_remover.h"
#include "size_reducer/special/redundant_set_variable_remover.h"
#include "size_reducer/special/precedence_fixed_variable_remover.h"
#include "size_reducer/special/small_group_fixed_variable_remover.h"
#include "size_reducer/problem_size_reducer.h"

#include "extractor/selection_extractor.h"
#include "extractor/dependent_integer_variable_extractor.h"
#include "extractor/dependent_variable_eliminator.h"
#include "extractor/partial_feasible_enumerator.h"
#include "extractor/dependent_binary_variable_extractor.h"
#include "extractor/gf2_solver.h"
#include "extractor/flippable_variable_pair.h"
#include "extractor/flippable_variable_pair_extractor.h"
#include "extractor/pure_slack_variable_extractor.h"

#endif
/*****************************************************************************/
// END
/*****************************************************************************/
