/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_SOLUTION_SOLUTION_H__
#define PRINTEMPS_SOLUTION_SOLUTION_H__

namespace printemps::model {
/*****************************************************************************/
template <class T_Variable, class T_Expression>
class Model;
}  // namespace printemps::model

namespace printemps::model_handler {
/*****************************************************************************/
template <class T_Variable, class T_Expression>
class StateExporter;
}  // namespace printemps::model_handler

#include "sparse_solution.h"
#include "dense_solution.h"
#include "named_solution.h"
#include "evaluation_score.h"
#include "evaluation_score_diff.h"
#include "solution_score.h"
#include "solution_archive.h"
#include "incumbent_holder.h"

#endif
/*****************************************************************************/
// END
/*****************************************************************************/
